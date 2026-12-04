#include "PluginProcessor.h"

#include <iostream>

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    acna::lexicon::LexiconProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    const auto stats = processor.getStats();
    std::cout << "corpus blocks=" << stats.blocks << " files=" << stats.files << std::endl;
    if (stats.blocks < 16)
    {
        std::cerr << "demo corpus did not build" << std::endl;
        return 1;
    }

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    double energy = 0.0;
    double phase = 0.0;

    for (int block = 0; block < 80; ++block)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float value = 0.4f * (float) std::sin (phase);
            phase += juce::MathConstants<double>::twoPi * 220.0 / 48000.0;
            buffer.setSample (0, i, value);
            buffer.setSample (1, i, value);
        }

        processor.processBlock (buffer, midi);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                energy += (double) buffer.getSample (ch, i) * buffer.getSample (ch, i);
    }

    std::cout << "energy=" << energy << " lastMatch=" << processor.getLastMatch() << std::endl;

    if (processor.getLastMatch() < 0 || energy < 1.0e-4)
    {
        std::cerr << "concatenator produced no match or no output" << std::endl;
        return 1;
    }

    juce::MemoryBlock state;
    processor.getStateInformation (state);
    if (state.getSize() == 0)
    {
        std::cerr << "state serialisation failed" << std::endl;
        return 1;
    }

    // Corpus pack round-trip.
    const auto pack = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("acna_lexicon_smoke.acnalex");
    juce::String packError;
    if (! processor.saveCorpusPack (pack, packError))
    {
        std::cerr << "corpus pack save failed: " << packError << std::endl;
        return 1;
    }

    processor.clearCorpus();
    if (processor.getStats().blocks != 0)
    {
        std::cerr << "clearCorpus left blocks behind" << std::endl;
        return 1;
    }

    if (! processor.loadCorpusPack (pack, packError)
        || processor.getStats().blocks < 16)
    {
        std::cerr << "corpus pack load failed: " << packError << std::endl;
        return 1;
    }
    pack.deleteFile();

    // MIDI note-on should trigger a corpus block.
    juce::MidiBuffer midiNote;
    midiNote.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    processor.processBlock (buffer, midiNote);
    if (processor.getLastMatch() < 0)
    {
        std::cerr << "MIDI note did not trigger a block" << std::endl;
        return 1;
    }

    processor.releaseResources();
    std::cout << "ACNA LEXICON smoke: PASS" << std::endl;
    return 0;
}


