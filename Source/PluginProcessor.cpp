#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace acna::lexicon
{
class LexiconProcessor::LoadThread final : public juce::Thread
{
public:
    LoadThread (LexiconProcessor& ownerIn, juce::File folderIn,
                double sampleRateIn, int generationIn)
        : juce::Thread ("LEXICON corpus analysis"), owner (ownerIn),
          folder (std::move (folderIn)), sampleRate (sampleRateIn),
          generation (generationIn)
    {
    }

    void run() override
    {
        Corpus loaded;
        juce::String error;
        const bool success = CorpusBuilder::loadFolder (
            loaded, folder, sampleRate, error, [this] (float progress)
            {
                if (! threadShouldExit())
                    owner.loadProgress.store (progress);
            });

        if (threadShouldExit())
            return;

        auto corpus = std::make_shared<Corpus> (std::move (loaded));
        auto alive = owner.aliveFlag;
        auto* target = &owner;

        juce::MessageManager::callAsync (
            [target, alive, corpus, error, success, folder = folder,
             generation = generation]() mutable
            {
                if (alive->load())
                    target->finishCorpusLoad (std::move (*corpus), folder, success,
                                              error, generation);
            });
    }

private:
    LexiconProcessor& owner;
    juce::File folder;
    double sampleRate = 48000.0;
    int generation = 0;
};

LexiconProcessor::LexiconProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createLayout())
{
}

LexiconProcessor::~LexiconProcessor()
{
    if (aliveFlag != nullptr)
        aliveFlag->store (false);
    cancelLoadThread();
}
void LexiconProcessor::cancelLoadThread()
{
    if (loadThread != nullptr)
    {
        loadThread->signalThreadShouldExit();
        loadThread->stopThread (5000);
        loadThread.reset();
    }
}
void LexiconProcessor::startCorpusLoad (const juce::File& folder)
{
    cancelLoadThread();
    const int generation = ++loadGeneration;
    {
        const juce::ScopedLock lock (loadInfoLock);
        loadError.clear();
    }
    loadProgress.store (0.0f);
    loading.store (true);
    loadThread = std::make_unique<LoadThread> (*this, folder,
                                               getSampleRate() > 0.0 ? getSampleRate() : 48000.0,
                                               generation);
    loadThread->startThread();
}

juce::String LexiconProcessor::getLoadError() const
{
    const juce::ScopedLock lock (loadInfoLock);
    return loadError;
}
void LexiconProcessor::finishCorpusLoad (Corpus&& loaded, const juce::File& folder,
                                         bool success, const juce::String& error,
                                         int generation)
{
    if (generation != loadGeneration.load())
        return;

    loading.store (false);
    loadProgress.store (1.0f);

    if (! success || loaded.blocks.empty())
    {
        const juce::ScopedLock lock (loadInfoLock);
        loadError = error.isNotEmpty() ? error : "The corpus loaded no blocks.";
        return;
    }

    {
        const juce::ScopedWriteLock lock (corpusLock);
        corpus = std::move (loaded);
        corpusName = corpus.name;
        corpusPath = folder.getFullPathName();
        numBlocks.store (corpus.size());
        numFiles.store (corpus.numFiles);
        corpusLoaded.store (true);
        lastMatch.store (-1);
    }

    ++corpusRevision;
    lastSearchBlock = -1;
    resetVoices();
}

juce::AudioProcessorValueTreeState::ParameterLayout LexiconProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using Range = juce::NormalisableRange<float>;
    const auto plain = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 2); });

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Mix", Range (0.0f, 1.0f), 1.0f, plain));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "novelty", 1 }, "Novelty", Range (0.0f, 1.0f), 0.15f, plain));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crossfade", 1 }, "Crossfade",
        Range (2.0f, 120.0f, 1.0f), 20.0f, plain));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tone", 1 }, "Tone", Range (0.0f, 1.0f), 0.82f, plain));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "target", 1 }, "Target",
        juce::StringArray { "Input", "Sidechain" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        Range (-24.0f, 6.0f, 0.1f), 0.0f, plain));

    return layout;
}

void LexiconProcessor::prepareToPlay (double sampleRate, int)
{
    extractor.prepare (sampleRate);
    resetVoices();
    targetRing.fill (0.0f);
    toneState.fill (0.0f);
    targetWrite = 0;
    sinceHop = 0;
    targetSamples = 0;

    if (getStats().blocks == 0)
        loadDemoCorpus();
}

void LexiconProcessor::releaseResources()
{
    resetVoices();
}

void LexiconProcessor::resetVoices()
{
    for (auto& voice : voices)
        voice = {};
}

bool LexiconProcessor::loadCorpus (const juce::File& folder, juce::String& error)
{
    ++loadGeneration;
    loading.store (false);
    Corpus loaded;
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    if (! CorpusBuilder::loadFolder (loaded, folder, sr, error))
        return false;

    {
        const juce::ScopedWriteLock lock (corpusLock);
        corpus = std::move (loaded);
        corpusName = corpus.name;
        corpusPath = folder.getFullPathName();
        numBlocks.store (corpus.size());
        numFiles.store (corpus.numFiles);
        corpusLoaded.store (true);
        lastMatch.store (-1);
    }

    ++corpusRevision;
    lastSearchBlock = -1;
    resetVoices();
    return true;
}

void LexiconProcessor::loadDemoCorpus()
{
    ++loadGeneration;
    loading.store (false);
    Corpus demo;
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    CorpusBuilder::loadDemo (demo, sr);

    {
        const juce::ScopedWriteLock lock (corpusLock);
        corpus = std::move (demo);
        corpusName = corpus.name;
        corpusPath.clear();
        numBlocks.store (corpus.size());
        numFiles.store (corpus.numFiles);
        corpusLoaded.store (true);
        lastMatch.store (-1);
    }

    ++corpusRevision;
    lastSearchBlock = -1;
    resetVoices();
}

void LexiconProcessor::clearCorpus()
{
    ++loadGeneration;
    loading.store (false);
    {
        const juce::ScopedWriteLock lock (corpusLock);
        corpus.clear();
        corpusName.clear();
        corpusPath.clear();
        numBlocks.store (0);
        numFiles.store (0);
        corpusLoaded.store (false);
        lastMatch.store (-1);
    }

    ++corpusRevision;
    lastSearchBlock = -1;
    resetVoices();
}

bool LexiconProcessor::saveCorpusPack (const juce::File& file, juce::String& error) const
{
    const juce::ScopedReadLock lock (corpusLock);
    return CorpusBuilder::savePack (corpus, file, error);
}

bool LexiconProcessor::loadCorpusPack (const juce::File& file, juce::String& error)
{
    ++loadGeneration;
    loading.store (false);
    Corpus loaded;
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    if (! CorpusBuilder::loadPack (loaded, file, sr, error))
        return false;

    {
        const juce::ScopedWriteLock lock (corpusLock);
        corpus = std::move (loaded);
        corpusName = corpus.name;
        corpusPath = file.getFullPathName();
        numBlocks.store (corpus.size());
        numFiles.store (corpus.numFiles);
        corpusLoaded.store (true);
        lastMatch.store (-1);
    }

    ++corpusRevision;
    lastSearchBlock = -1;
    resetVoices();
    return true;
}

LexiconProcessor::Stats LexiconProcessor::getStats() const
{
    const juce::ScopedReadLock lock (corpusLock);
    Stats stats;
    stats.blocks = corpus.size();
    stats.files = corpus.numFiles;
    stats.loaded = ! corpus.empty();
    stats.name = corpus.name;
    return stats;
}

std::vector<std::array<float, 2>> LexiconProcessor::getMapPoints() const
{
    const juce::ScopedReadLock lock (corpusLock);
    return CorpusBuilder::mapPoints (corpus);
}

juce::String LexiconProcessor::getCorpusPath() const
{
    const juce::ScopedReadLock lock (corpusLock);
    return corpusPath;
}

void LexiconProcessor::triggerVoice (int block, int revision)
{
    int choice = -1;
    for (int i = 0; i < (int) voices.size(); ++i)
        if (voices[(size_t) i].block < 0)
        {
            choice = i;
            break;
        }

    if (choice < 0)
        choice = random.nextInt ((int) voices.size());

    voices[(size_t) choice] = { block, 0, revision };
}

void LexiconProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    const float mix = parameters.getRawParameterValue ("mix")->load();
    const float novelty = parameters.getRawParameterValue ("novelty")->load();
    const float crossfadeMs = parameters.getRawParameterValue ("crossfade")->load();
    const float tone = parameters.getRawParameterValue ("tone")->load();
    const float outputDb = parameters.getRawParameterValue ("output")->load();
    const float outputGain = juce::Decibels::decibelsToGain (outputDb);

    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    const int fadeSamples = juce::jlimit (8, CorpusBuilder::blockSize / 2,
                                          (int) std::round (crossfadeMs * 0.001 * sr));
    const float cutoff = 180.0f * std::pow (45.0f, juce::jlimit (0.0f, 1.0f, tone));
    const float toneCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi
                                             * cutoff / (float) sr);

    auto* left = buffer.getWritePointer (0);
    auto* right = numOut > 1 ? buffer.getWritePointer (1) : left;

    const int targetSource = (int) parameters.getRawParameterValue ("target")->load();
    auto sidechain = getBusBuffer (buffer, true, 1);
    const bool useSidechain = targetSource == 1
                              && sidechain.getNumChannels() > 0
                              && sidechain.getNumSamples() == numSamples;
    const float* targetLeft = useSidechain ? sidechain.getReadPointer (0) : left;
    const float* targetRight = useSidechain
                                   ? sidechain.getReadPointer (juce::jmin (1, sidechain.getNumChannels() - 1))
                                   : right;

    {
        const juce::ScopedReadLock lock (corpusLock);
        const int revision = corpusRevision.load();
        const bool haveCorpus = ! corpus.empty();

        if (haveCorpus)
        {
            for (const auto metadata : midi)
            {
                const auto message = metadata.getMessage();
                if (message.isNoteOn())
                {
                    const int block = juce::jlimit (0, corpus.size() - 1,
                                                     (message.getNoteNumber() * corpus.size()) / 128);
                    triggerVoice (block, revision);
                    lastMatch.store (block);
                    lastSearchBlock = block;
                }
            }
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = left[i];
            const float inR = numOut > 1 ? right[i] : inL;
            const float targetL = useSidechain ? sidechain.getSample (0, i) : inL;
            const float targetR = useSidechain
                                      ? sidechain.getSample (juce::jmin (1, sidechain.getNumChannels() - 1), i)
                                      : inR;

            float wetL = 0.0f;
            float wetR = 0.0f;

            if (haveCorpus)
            {
                for (auto& voice : voices)
                {
                    if (voice.block < 0 || voice.revision != revision
                        || voice.block >= corpus.size())
                    {
                        voice.block = -1;
                        continue;
                    }

                    const auto& block = corpus.blocks[(size_t) voice.block];
                    const int length = (int) block.left.size();

                    if (voice.pos >= length)
                    {
                        voice.block = -1;
                        continue;
                    }

                    const float fadeIn = (float) juce::jmin (voice.pos, fadeSamples)
                                         / (float) fadeSamples;
                    const float fadeOut = (float) juce::jmin (length - voice.pos, fadeSamples)
                                          / (float) fadeSamples;
                    const float gain = juce::jmin (1.0f, juce::jmin (fadeIn, fadeOut));

                    wetL += block.left[(size_t) voice.pos] * gain;
                    wetR += block.right[(size_t) voice.pos] * gain;
                    ++voice.pos;
                }
            }

            wetL = std::tanh (wetL);
            wetR = std::tanh (wetR);

            float outL = inL * (1.0f - mix) + wetL * mix;
            float outR = inR * (1.0f - mix) + wetR * mix;

            toneState[0] += toneCoeff * (outL - toneState[0]);
            toneState[1] += toneCoeff * (outR - toneState[1]);
            outL = toneState[0] * outputGain;
            outR = toneState[1] * outputGain;

            left[i] = juce::jlimit (-1.0f, 1.0f, outL);
            if (numOut > 1)
                right[i] = juce::jlimit (-1.0f, 1.0f, outR);

            // Accumulate the target and trigger a new corpus block every hop.
            const float mono = 0.5f * (targetL + targetR);
            targetRing[(size_t) targetWrite] = mono;
            targetWrite = (targetWrite + 1) % (int) targetRing.size();
            ++targetSamples;
            ++sinceHop;

            if (haveCorpus && targetSamples >= (juce::int64) DescriptorExtractor::getFftSize()
                && sinceHop >= DescriptorExtractor::getHopSize())
            {
                sinceHop = 0;

                std::array<float, DescriptorExtractor::getFftSize()> targetBlock {};
                float rms = 0.0f;
                for (int s = 0; s < (int) targetBlock.size(); ++s)
                {
                    targetBlock[(size_t) s] = targetRing[(size_t) ((targetWrite + s)
                                                                  % (int) targetRing.size())];
                    rms += targetBlock[(size_t) s] * targetBlock[(size_t) s];
                }
                rms = std::sqrt (rms / (float) targetBlock.size());

                if (rms > 1.0e-4f)
                {
                    const auto descriptor = extractor.extract (targetBlock.data(),
                                                               (int) targetBlock.size());
                    const auto match = CorpusBuilder::findBest (corpus, descriptor,
                                                                novelty, random,
                                                                lastSearchBlock);
                    if (match.block >= 0)
                    {
                        triggerVoice (match.block, revision);
                        lastMatch.store (match.block);
                        lastSearchBlock = match.block;
                    }
                }
            }
        }
    }
}

juce::AudioProcessorEditor* LexiconProcessor::createEditor()
{
    return new LexiconEditor (*this);
}

void LexiconProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    state.setProperty ("corpusPath", getCorpusPath(), nullptr);
    state.setProperty ("corpusName", getStats().name, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void LexiconProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    if (state.isValid())
        parameters.replaceState (state);
}
} // namespace acna::lexicon

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new acna::lexicon::LexiconProcessor();
}













