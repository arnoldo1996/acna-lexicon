#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/Corpus.h"

#include <array>
#include <atomic>

namespace acna::lexicon
{
class LexiconProcessor final : public juce::AudioProcessor
{
public:
    LexiconProcessor();
    ~LexiconProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ACNA LEXICON"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    struct Stats
    {
        int blocks = 0;
        int files = 0;
        bool loaded = false;
        juce::String name;
    };

    bool loadCorpus (const juce::File& folder, juce::String& error);
    void startCorpusLoad (const juce::File& folder);
    bool isLoading() const { return loading.load(); }
    float getLoadProgress() const { return loadProgress.load(); }
    juce::String getLoadError() const;
    bool saveCorpusPack (const juce::File& file, juce::String& error) const;
    bool loadCorpusPack (const juce::File& file, juce::String& error);
    void loadDemoCorpus();
    void clearCorpus();

    Stats getStats() const;
    std::vector<std::array<float, 2>> getMapPoints() const;
    int getLastMatch() const { return lastMatch.load(); }
    juce::String getCorpusPath() const;

    juce::AudioProcessorValueTreeState parameters;

private:
    struct Voice
    {
        int block = -1;
        int pos = 0;
        int revision = -1;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    class LoadThread;
    void triggerVoice (int block, int revision);
    void finishCorpusLoad (Corpus&& loaded, const juce::File& folder, bool success,
                            const juce::String& error, int generation);
    void cancelLoadThread();
    void resetVoices();

    mutable juce::ReadWriteLock corpusLock;
    Corpus corpus;
    std::atomic<int> corpusRevision { 0 };
    std::atomic<int> lastMatch { -1 };
    std::atomic<int> numBlocks { 0 };
    std::atomic<int> numFiles { 0 };
    std::atomic<bool> corpusLoaded { false };
    juce::String corpusName;
    juce::String corpusPath;

    DescriptorExtractor extractor;
    std::array<Voice, 16> voices {};
    std::array<float, 4096> targetRing {};
    std::array<float, 2> toneState {};
    int lastSearchBlock = -1;
    int targetWrite = 0;
    int sinceHop = 0;
    juce::int64 targetSamples = 0;
    std::unique_ptr<LoadThread> loadThread;
    std::shared_ptr<std::atomic<bool>> aliveFlag = std::make_shared<std::atomic<bool>> (true);
    std::atomic<int> loadGeneration { 0 };
    std::atomic<bool> loading { false };
    std::atomic<float> loadProgress { 0.0f };
    mutable juce::CriticalSection loadInfoLock;
    juce::String loadError;
    juce::Random random { 0x1ec1c0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexiconProcessor)
};
} // namespace acna::lexicon


