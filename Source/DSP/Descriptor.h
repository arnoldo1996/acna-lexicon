#pragma once

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <vector>

namespace acna::lexicon
{
/** Fixed-size perceptual descriptor used for corpus and target blocks. */
struct Descriptor
{
    static constexpr int kMfcc = 13;
    static constexpr int kExtra = 5;
    static constexpr int kSize = kMfcc + kExtra;

    std::array<float, kSize> values {};
};

/**
    Extracts an MFCC + spectral descriptor from a fixed block.

    The descriptor follows the usual concatenative-synthesis recipe: log mel
    energies projected by a DCT, plus centroid, flatness, rolloff, loudness and
    zero-crossing rate. All work is done into preallocated buffers so the audio
    thread can call extract() without allocating.
*/
class DescriptorExtractor
{
public:
    explicit DescriptorExtractor (int fftOrder = 11);

    void prepare (double sampleRate);
    Descriptor extract (const float* mono, int numSamples);

    static constexpr int getFftSize() { return 1 << 11; }
    static constexpr int getHopSize() { return getFftSize() / 2; }

private:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numBins = fftSize / 2;
    static constexpr int numMel = 26;

    void buildMelBank();

    juce::dsp::FFT fft { fftOrder };
    std::array<float, fftSize * 2> fftData {};
    std::array<float, fftSize> window {};
    std::vector<float> melBank; // numMel * (numBins + 1)
    double sampleRate = 48000.0;
};
} // namespace acna::lexicon
