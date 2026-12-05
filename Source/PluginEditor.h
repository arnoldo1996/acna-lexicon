#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/ValueDisplay.h"

namespace acna::lexicon
{
class LexiconEditor final : public juce::AudioProcessorEditor,
                            private juce::Timer,
                            private theme::BrandPaletteBootstrap
{
public:
    explicit LexiconEditor (LexiconProcessor&);
    ~LexiconEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void chooseCorpus();
    void choosePackToSave();
    void choosePackToLoad();
    void refreshLabels();

    LexiconProcessor& processor;
    theme::LexiconLnf lnf;

    juce::TextButton loadButton { "LOAD CORPUS" };
    juce::TextButton demoButton { "DEMO" };
    juce::TextButton clearButton { "CLEAR" };
    juce::TextButton savePackButton { "SAVE PACK" };
    juce::TextButton loadPackButton { "LOAD PACK" };

    juce::Slider mixSlider, noveltySlider, crossfadeSlider, toneSlider, outputSlider;
    juce::Label mixLabel, noveltyLabel, crossfadeLabel, toneLabel, outputLabel;
    ValueDisplay mixValue, noveltyValue, crossfadeValue, toneValue, outputValue;
    juce::Label statsLabel, matchLabel, corpusLabel;
    juce::Label targetLabel;
    juce::ComboBox targetBox;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> mapBounds;
    juce::Rectangle<int> infoBounds;
    juce::String lastLoadError;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> mixAttachment, noveltyAttachment, crossfadeAttachment,
                                toneAttachment, outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> targetAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexiconEditor)
};
} // namespace acna::lexicon



