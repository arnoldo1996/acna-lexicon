#include "DSP/Corpus.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace acna::lexicon
{
void Corpus::clear()
{
    blocks.clear();
    neighbours.clear();
    mean.fill (0.0f);
    stddev.fill (1.0f);
    numFiles = 0;
    name.clear();
}

namespace
{
    std::array<float, Descriptor::kSize> normalise (const Descriptor& d,
                                                    const Corpus& corpus)
    {
        std::array<float, Descriptor::kSize> out {};
        for (int i = 0; i < Descriptor::kSize; ++i)
            out[(size_t) i] = (d.values[(size_t) i] - corpus.mean[(size_t) i])
                              / juce::jmax (1.0e-4f, corpus.stddev[(size_t) i]);
        return out;
    }
}

bool CorpusBuilder::loadFolder (Corpus& corpus, const juce::File& folder,
                                double sampleRate, juce::String& error,
                                std::function<void(float)> progress)
{
    corpus.clear();
    corpus.sampleRate = sampleRate;

    if (! folder.isDirectory())
    {
        error = "Choose a folder containing audio files.";
        return false;
    }

    auto files = folder.findChildFiles (juce::File::findFiles, true,
                                        "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    files.sort();

    if (files.isEmpty())
    {
        error = "No supported audio files found in that folder.";
        return false;
    }

    DescriptorExtractor extractor;
    extractor.prepare (sampleRate);

    int used = 0;
    for (const auto& file : files)
    {
        if (used >= maxFiles || (int) corpus.blocks.size() >= maxBlocks)
            break;

        appendFileBlocks (corpus, file, sampleRate, extractor);
        ++used;
        if (progress)
            progress ((float) used / (float) juce::jmin (maxFiles, files.size()));
    }

    if (corpus.blocks.empty())
    {
        error = "The selected folder produced no usable blocks.";
        return false;
    }

    corpus.numFiles = used;
    corpus.name = folder.getFileName();
    buildNormalisation (corpus);
    buildGraph (corpus);
    if (progress)
        progress (1.0f);
    return true;
}

void CorpusBuilder::loadDemo (Corpus& corpus, double sampleRate)
{
    corpus.clear();
    corpus.sampleRate = sampleRate;

    DescriptorExtractor extractor;
    extractor.prepare (sampleRate);
    juce::Random random (0x1ec1c0);

    for (int i = 0; i < 36; ++i)
    {
        CorpusBlock block;
        block.left.resize ((size_t) blockSize);
        block.right.resize ((size_t) blockSize);
        block.source = "DEMO";

        const float frequency = 55.0f * std::pow (2.0f, random.nextFloat() * 5.4f);
        const float decay = 1.5f + random.nextFloat() * 7.0f;
        const float noise = random.nextFloat() * 0.25f;
        const float pan = random.nextFloat() * 2.0f - 1.0f;
        const float phase = random.nextFloat() * juce::MathConstants<float>::twoPi;

        std::vector<float> mono ((size_t) blockSize, 0.0f);

        for (int s = 0; s < blockSize; ++s)
        {
            const float t = (float) s / (float) blockSize;
            const float env = std::exp (-t * decay) * (1.0f - std::exp (-t * 80.0f));
            const float tone = std::sin (juce::MathConstants<float>::twoPi * frequency * t + phase)
                               + 0.35f * std::sin (juce::MathConstants<float>::twoPi
                                                   * frequency * 2.01f * t + phase * 0.7f);
            const float click = (s < 24 ? (1.0f - (float) s / 24.0f) : 0.0f)
                                * (random.nextFloat() * 2.0f - 1.0f);
            const float value = (tone * 0.35f + click * 0.5f
                                 + (random.nextFloat() * 2.0f - 1.0f) * noise) * env;
            const float l = value * (0.75f - 0.25f * pan);
            const float r = value * (0.75f + 0.25f * pan);
            block.left[(size_t) s] = l;
            block.right[(size_t) s] = r;
            mono[(size_t) s] = 0.5f * (l + r);
        }

        block.descriptor = extractor.extract (mono.data(), blockSize);
        corpus.blocks.push_back (std::move (block));
    }

    corpus.numFiles = 36;
    corpus.name = "DEMO CORPUS";
    buildNormalisation (corpus);
    buildGraph (corpus);
}

void CorpusBuilder::appendFileBlocks (Corpus& corpus, const juce::File& file,
                                      double sampleRate, DescriptorExtractor& extractor)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return;

    const int srcChannels = juce::jlimit (1, 2, (int) reader->numChannels);
    const int maxSourceSamples = (int) juce::jmin ((juce::int64) (sampleRate * 30.0),
                                                   reader->lengthInSamples);
    if (maxSourceSamples <= 0)
        return;

    juce::AudioBuffer<float> source (srcChannels, maxSourceSamples);
    source.clear();
    reader->read (&source, 0, maxSourceSamples, 0, true, true);

    const double ratio = sampleRate / juce::jmax (1.0, reader->sampleRate);
    const int outLength = juce::jmax (1, (int) std::round ((double) maxSourceSamples * ratio));
    juce::AudioBuffer<float> converted (2, outLength);
    converted.clear();

    for (int ch = 0; ch < 2; ++ch)
    {
        const float* src = source.getReadPointer (juce::jmin (ch, srcChannels - 1));
        float* dst = converted.getWritePointer (ch);

        for (int i = 0; i < outLength; ++i)
        {
            const double pos = (double) i / ratio;
            const int i0 = juce::jlimit (0, maxSourceSamples - 1, (int) std::floor (pos));
            const int i1 = juce::jlimit (0, maxSourceSamples - 1, i0 + 1);
            const float frac = (float) (pos - (double) i0);
            dst[i] = src[i0] + (src[i1] - src[i0]) * frac;
        }
    }

    for (int start = 0; start + blockSize <= outLength; start += hopSize)
    {
        if ((int) corpus.blocks.size() >= maxBlocks)
            break;
        appendBlock (corpus, converted, start, file.getFileName(), extractor);
    }
}

void CorpusBuilder::appendBlock (Corpus& corpus, const juce::AudioBuffer<float>& audio,
                                 int start, const juce::String& source,
                                 DescriptorExtractor& extractor)
{
    if (audio.getNumSamples() < start + blockSize)
        return;

    CorpusBlock block;
    block.left.resize ((size_t) blockSize);
    block.right.resize ((size_t) blockSize);
    block.source = source;

    const float* l = audio.getReadPointer (0, start);
    const float* r = audio.getReadPointer (juce::jmin (1, audio.getNumChannels() - 1), start);

    std::vector<float> mono ((size_t) blockSize, 0.0f);
    for (int i = 0; i < blockSize; ++i)
    {
        block.left[(size_t) i] = l[i];
        block.right[(size_t) i] = r[i];
        mono[(size_t) i] = 0.5f * (l[i] + r[i]);
    }

    block.descriptor = extractor.extract (mono.data(), blockSize);
    corpus.blocks.push_back (std::move (block));
}

void CorpusBuilder::buildNormalisation (Corpus& corpus)
{
    if (corpus.blocks.empty())
        return;

    corpus.mean.fill (0.0f);
    corpus.stddev.fill (0.0f);

    for (const auto& block : corpus.blocks)
        for (int i = 0; i < Descriptor::kSize; ++i)
            corpus.mean[(size_t) i] += block.descriptor.values[(size_t) i];

    for (int i = 0; i < Descriptor::kSize; ++i)
        corpus.mean[(size_t) i] /= (float) corpus.blocks.size();

    for (const auto& block : corpus.blocks)
        for (int i = 0; i < Descriptor::kSize; ++i)
        {
            const float d = block.descriptor.values[(size_t) i] - corpus.mean[(size_t) i];
            corpus.stddev[(size_t) i] += d * d;
        }

    for (int i = 0; i < Descriptor::kSize; ++i)
        corpus.stddev[(size_t) i] = std::sqrt (corpus.stddev[(size_t) i]
                                               / (float) corpus.blocks.size());

    for (auto& block : corpus.blocks)
        block.normalised = normalise (block.descriptor, corpus);
}

MatchResult CorpusBuilder::findBest (const Corpus& corpus, const Descriptor& target,
                                     float novelty, juce::Random& random,
                                     int centreBlock)
{
    MatchResult result;
    if (corpus.blocks.empty())
        return result;

    const auto normalisedTarget = normalise (target, corpus);
    constexpr int topCount = 8;
    std::array<int, topCount> indices {};
    std::array<float, topCount> distances {};
    indices.fill (-1);
    distances.fill (std::numeric_limits<float>::max());

    int used = 0;

    auto consider = [&] (int b)
    {
        if (b < 0 || b >= (int) corpus.blocks.size())
            return;

        const auto& block = corpus.blocks[(size_t) b];
        float distance = 0.0f;

        for (int i = 0; i < Descriptor::kSize; ++i)
        {
            const float weight = i < Descriptor::kMfcc ? 1.0f : 0.55f;
            const float d = normalisedTarget[(size_t) i] - block.normalised[(size_t) i];
            distance += weight * d * d;
        }

        if (used < topCount || distance < distances[(size_t) topCount - 1])
        {
            int insert = juce::jmin (used, topCount - 1);
            while (insert > 0 && distances[(size_t) insert - 1] > distance)
            {
                distances[(size_t) insert] = distances[(size_t) insert - 1];
                indices[(size_t) insert] = indices[(size_t) insert - 1];
                --insert;
            }
            distances[(size_t) insert] = distance;
            indices[(size_t) insert] = b;
            used = juce::jmin (used + 1, topCount);
        }
    };

    // Synaptic mode: walk the local similarity graph from the previous match
    // and add a small random sample so the path can escape a bad neighbourhood.
    if (centreBlock >= 0 && centreBlock < (int) corpus.blocks.size()
        && ! corpus.neighbours.empty())
    {
        consider (centreBlock);

        for (int neighbour : corpus.neighbours[(size_t) centreBlock])
            consider (neighbour);

        const int randomProbes = juce::jmin (96, (int) corpus.blocks.size());
        for (int i = 0; i < randomProbes; ++i)
            consider (random.nextInt ((int) corpus.blocks.size()));
    }
    else
    {
        for (int b = 0; b < (int) corpus.blocks.size(); ++b)
            consider (b);
    }

    const int slots = juce::jlimit (1, juce::jmax (1, used),
                                    1 + (int) std::floor (juce::jlimit (0.0f, 1.0f, novelty) * 7.0f));
    const int pick = novelty > 0.01f ? random.nextInt (slots) : 0;
    result.block = indices[(size_t) pick];
    result.distance = distances[(size_t) pick];
    return result;
}

void CorpusBuilder::buildGraph (Corpus& corpus, int neighboursPerBlock)
{
    const int n = (int) corpus.blocks.size();
    corpus.neighbours.assign ((size_t) n, {});

    if (n < 2 || neighboursPerBlock <= 0)
        return;

    const int k = juce::jmin (neighboursPerBlock, n - 1);

    for (int a = 0; a < n; ++a)
    {
        std::array<int, 32> bestIndices {};
        std::array<float, 32> bestDistances {};
        const int slots = juce::jmin (k, (int) bestIndices.size());
        bestIndices.fill (-1);
        bestDistances.fill (std::numeric_limits<float>::max());
        int used = 0;

        for (int b = 0; b < n; ++b)
        {
            if (a == b)
                continue;

            float distance = 0.0f;
            for (int i = 0; i < Descriptor::kSize; ++i)
            {
                const float d = corpus.blocks[(size_t) a].normalised[(size_t) i]
                                - corpus.blocks[(size_t) b].normalised[(size_t) i];
                distance += d * d;
            }

            if (used < slots || distance < bestDistances[(size_t) slots - 1])
            {
                int insert = juce::jmin (used, slots - 1);
                while (insert > 0 && bestDistances[(size_t) insert - 1] > distance)
                {
                    bestDistances[(size_t) insert] = bestDistances[(size_t) insert - 1];
                    bestIndices[(size_t) insert] = bestIndices[(size_t) insert - 1];
                    --insert;
                }
                bestDistances[(size_t) insert] = distance;
                bestIndices[(size_t) insert] = b;
                used = juce::jmin (used + 1, slots);
            }
        }

        corpus.neighbours[(size_t) a].reserve ((size_t) used);
        for (int i = 0; i < used; ++i)
            if (bestIndices[(size_t) i] >= 0)
                corpus.neighbours[(size_t) a].push_back (bestIndices[(size_t) i]);
    }
}

bool CorpusBuilder::savePack (const Corpus& corpus, const juce::File& file, juce::String& error)
{
    if (corpus.blocks.empty())
    {
        error = "There is no corpus to save.";
        return false;
    }

    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream out (file);

    if (! out.openedOk())
    {
        error = "Could not open the corpus pack for writing.";
        return false;
    }

    out.writeInt (0x41434e41); // ACNA
    out.writeInt (1);          // version
    out.writeDouble (corpus.sampleRate);
    out.writeString (corpus.name);
    out.writeInt (corpus.numFiles);
    out.writeInt ((int) corpus.blocks.size());

    for (const auto& block : corpus.blocks)
    {
        out.writeString (block.source);
        out.writeInt ((int) block.left.size());

        for (float value : block.descriptor.values)
            out.writeFloat (value);

        for (int i = 0; i < (int) block.left.size(); ++i)
        {
            out.writeFloat (block.left[(size_t) i]);
            out.writeFloat (block.right[(size_t) i]);
        }
    }

    if (out.getStatus().failed())
    {
        error = "Writing the corpus pack failed.";
        return false;
    }

    return true;
}

bool CorpusBuilder::loadPack (Corpus& corpus, const juce::File& file, double sampleRate,
                              juce::String& error)
{
    juce::FileInputStream in (file);

    if (! in.openedOk())
    {
        error = "Could not open the corpus pack.";
        return false;
    }

    if (in.readInt() != 0x41434e41 || in.readInt() != 1)
    {
        error = "That file is not an ACNA LEXICON corpus pack.";
        return false;
    }

    Corpus loaded;
    loaded.sampleRate = in.readDouble();
    loaded.name = in.readString();
    loaded.numFiles = in.readInt();
    const int count = in.readInt();

    if (loaded.sampleRate > 0.0 && sampleRate > 0.0
        && std::abs (loaded.sampleRate - sampleRate) > 1.0)
    {
        error = "This corpus pack was analysed at "
                + juce::String (loaded.sampleRate, 0)
                + " Hz. Rebuild the corpus in this "
                + juce::String (sampleRate, 0) + " Hz session.";
        return false;
    }

    if (count <= 0 || count > maxBlocks)
    {
        error = "The corpus pack has an invalid block count.";
        return false;
    }

    loaded.blocks.reserve ((size_t) count);

    for (int b = 0; b < count; ++b)
    {
        CorpusBlock block;
        block.source = in.readString();
        const int length = in.readInt();

        if (length <= 0 || length > blockSize * 4)
        {
            error = "The corpus pack has an invalid block length.";
            return false;
        }

        for (float& value : block.descriptor.values)
            value = in.readFloat();

        block.left.resize ((size_t) length);
        block.right.resize ((size_t) length);

        for (int i = 0; i < length; ++i)
        {
            block.left[(size_t) i] = in.readFloat();
            block.right[(size_t) i] = in.readFloat();
        }

        loaded.blocks.push_back (std::move (block));
    }

    if (in.getStatus().failed())
    {
        error = "The corpus pack ended unexpectedly.";
        return false;
    }

    if (loaded.sampleRate <= 0.0)
        loaded.sampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;

    buildNormalisation (loaded);
    buildGraph (loaded);
    corpus = std::move (loaded);
    return true;
}

std::vector<std::array<float, 2>> CorpusBuilder::mapPoints (const Corpus& corpus)
{
    std::vector<std::array<float, 2>> points;
    if (corpus.blocks.empty())
        return points;

    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    bool first = true;

    for (const auto& block : corpus.blocks)
    {
        const float x = block.normalised[1];
        const float y = block.normalised[2];
        if (first)
        {
            minX = maxX = x;
            minY = maxY = y;
            first = false;
        }
        else
        {
            minX = juce::jmin (minX, x);
            maxX = juce::jmax (maxX, x);
            minY = juce::jmin (minY, y);
            maxY = juce::jmax (maxY, y);
        }
    }

    const float rangeX = juce::jmax (1.0e-3f, maxX - minX);
    const float rangeY = juce::jmax (1.0e-3f, maxY - minY);

    points.reserve (corpus.blocks.size());
    for (const auto& block : corpus.blocks)
    {
        const float x = juce::jlimit (0.05f, 0.95f,
                                      (block.normalised[1] - minX) / rangeX * 0.9f + 0.05f);
        const float y = juce::jlimit (0.05f, 0.95f,
                                      (block.normalised[2] - minY) / rangeY * 0.9f + 0.05f);
        points.push_back ({ x, y });
    }

    return points;
}
} // namespace acna::lexicon

