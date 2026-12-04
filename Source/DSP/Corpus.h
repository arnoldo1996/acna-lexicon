#pragma once

#include "DSP/Descriptor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <array>
#include <vector>

namespace acna::lexicon
{
struct CorpusBlock
{
    std::vector<float> left;
    std::vector<float> right;
    Descriptor descriptor;
    std::array<float, Descriptor::kSize> normalised {};
    juce::String source;
};

struct Corpus
{
    std::vector<CorpusBlock> blocks;
    std::vector<std::vector<int>> neighbours;
    std::array<float, Descriptor::kSize> mean {};
    std::array<float, Descriptor::kSize> stddev {};
    int numFiles = 0;
    double sampleRate = 48000.0;
    juce::String name;

    void clear();
    bool empty() const { return blocks.empty(); }
    int size() const { return (int) blocks.size(); }
};

struct MatchResult
{
    int block = -1;
    float distance = 0.0f;
};

/** Load, index and search a corpus of short audio blocks. */
class CorpusBuilder
{
public:
    static bool loadFolder (Corpus& corpus, const juce::File& folder,
                            double sampleRate, juce::String& error,
                            std::function<void(float)> progress = {});
    static void loadDemo (Corpus& corpus, double sampleRate);
    static void buildNormalisation (Corpus& corpus);
    static void buildGraph (Corpus& corpus, int neighboursPerBlock = 8);
    static bool savePack (const Corpus& corpus, const juce::File& file, juce::String& error);
    static bool loadPack (Corpus& corpus, const juce::File& file, double sampleRate,
                          juce::String& error);
    static MatchResult findBest (const Corpus& corpus, const Descriptor& target,
                                 float novelty, juce::Random& random,
                                 int centreBlock = -1);

    /** Two-dimensional projection for the corpus map (x, y in 0..1). */
    static std::vector<std::array<float, 2>> mapPoints (const Corpus& corpus);

    static constexpr int blockSize = DescriptorExtractor::getFftSize();
    static constexpr int hopSize = DescriptorExtractor::getHopSize();
    static constexpr int maxBlocks = 3000;
    static constexpr int maxFiles = 64;

private:
    static void appendFileBlocks (Corpus& corpus, const juce::File& file,
                                  double sampleRate, DescriptorExtractor& extractor);
    static void appendBlock (Corpus& corpus, const juce::AudioBuffer<float>& audio,
                             int start, const juce::String& source,
                             DescriptorExtractor& extractor);
};
} // namespace acna::lexicon

