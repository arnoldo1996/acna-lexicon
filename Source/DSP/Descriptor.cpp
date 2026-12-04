#include "DSP/Descriptor.h"

#include <algorithm>
#include <cmath>

namespace acna::lexicon
{
namespace
{
    inline float hzToMel (float hz)
    {
        return 2595.0f * std::log10 (1.0f + hz / 700.0f);
    }

    inline float melToHz (float mel)
    {
        return 700.0f * (std::pow (10.0f, mel / 2595.0f) - 1.0f);
    }
}

DescriptorExtractor::DescriptorExtractor (int order)
    : fft (order)
{
    for (int i = 0; i < fftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi
                                                     * (float) i / (float) (fftSize - 1));
}

void DescriptorExtractor::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    buildMelBank();
}

void DescriptorExtractor::buildMelBank()
{
    constexpr int points = numMel + 2;
    std::array<float, points> hz {};
    std::array<float, points> mel {};

    const float lowMel = hzToMel (20.0f);
    const float highMel = hzToMel ((float) (sampleRate * 0.5));

    for (int i = 0; i < points; ++i)
    {
        mel[(size_t) i] = lowMel + (highMel - lowMel) * (float) i / (float) (points - 1);
        hz[(size_t) i] = melToHz (mel[(size_t) i]);
    }

    melBank.assign ((size_t) numMel * (size_t) (numBins + 1), 0.0f);

    for (int m = 0; m < numMel; ++m)
    {
        const float left = hz[(size_t) m];
        const float centre = hz[(size_t) m + 1];
        const float right = hz[(size_t) m + 2];

        for (int k = 0; k <= numBins; ++k)
        {
            const float freq = (float) k * (float) sampleRate / (float) fftSize;
            float weight = 0.0f;

            if (freq > left && freq <= centre)
                weight = (freq - left) / juce::jmax (1.0e-6f, centre - left);
            else if (freq > centre && freq < right)
                weight = (right - freq) / juce::jmax (1.0e-6f, right - centre);

            melBank[(size_t) m * (size_t) (numBins + 1) + (size_t) k] = weight;
        }
    }
}

Descriptor DescriptorExtractor::extract (const float* mono, int numSamples)
{
    Descriptor result;
    fftData.fill (0.0f);

    const int n = juce::jmin (numSamples, fftSize);
    double sumSquares = 0.0;
    int crossings = 0;
    float previous = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float x = mono[i];
        fftData[(size_t) i] = x * window[(size_t) i];
        sumSquares += (double) x * (double) x;
        if (i > 0 && ((x >= 0.0f) != (previous >= 0.0f)))
            ++crossings;
        previous = x;
    }

    const float rms = n > 0 ? (float) std::sqrt (sumSquares / (double) n) : 0.0f;
    const float zcr = n > 1 ? (float) crossings / (float) (n - 1) : 0.0f;

    fft.performFrequencyOnlyForwardTransform (fftData.data(), true);

    float magnitudeSum = 0.0f;
    float weightedSum = 0.0f;
    double logSum = 0.0;
    int logCount = 0;

    for (int k = 0; k <= numBins; ++k)
    {
        const float mag = juce::jmax (0.0f, fftData[(size_t) k]);
        const float freq = (float) k * (float) sampleRate / (float) fftSize;
        magnitudeSum += mag;
        weightedSum += mag * freq;
        if (mag > 1.0e-9f)
        {
            logSum += std::log ((double) mag);
            ++logCount;
        }
    }

    const float centroid = magnitudeSum > 1.0e-9f ? weightedSum / magnitudeSum : 0.0f;
    const float arithmetic = magnitudeSum / (float) (numBins + 1);
    const float geometric = logCount > 0 ? (float) std::exp (logSum / (double) logCount) : 0.0f;
    const float flatness = arithmetic > 1.0e-9f ? geometric / arithmetic : 0.0f;

    float cumulative = 0.0f;
    float rolloff = 0.0f;
    for (int k = 0; k <= numBins; ++k)
    {
        cumulative += fftData[(size_t) k];
        if (cumulative >= magnitudeSum * 0.85f)
        {
            rolloff = (float) k * (float) sampleRate / (float) fftSize;
            break;
        }
    }

    std::array<float, numMel> logMel {};
    for (int m = 0; m < numMel; ++m)
    {
        float energy = 0.0f;
        const float* weights = melBank.data() + (size_t) m * (size_t) (numBins + 1);
        for (int k = 0; k <= numBins; ++k)
            energy += weights[(size_t) k] * fftData[(size_t) k];
        logMel[(size_t) m] = std::log (juce::jmax (1.0e-12f, energy));
    }

    for (int c = 0; c < Descriptor::kMfcc; ++c)
    {
        float sum = 0.0f;
        for (int m = 0; m < numMel; ++m)
            sum += logMel[(size_t) m]
                   * std::cos (juce::MathConstants<float>::pi * (float) c
                               * ((float) m + 0.5f) / (float) numMel);
        result.values[(size_t) c] = sum / (float) numMel;
    }

    const float nyquist = (float) (sampleRate * 0.5);
    result.values[(size_t) Descriptor::kMfcc + 0] = centroid / juce::jmax (1.0f, nyquist);
    result.values[(size_t) Descriptor::kMfcc + 1] = flatness;
    result.values[(size_t) Descriptor::kMfcc + 2] = rolloff / juce::jmax (1.0f, nyquist);
    result.values[(size_t) Descriptor::kMfcc + 3] = rms;
    result.values[(size_t) Descriptor::kMfcc + 4] = zcr;

    return result;
}
} // namespace acna::lexicon
