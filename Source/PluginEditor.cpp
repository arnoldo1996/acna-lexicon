#include "PluginEditor.h"

#include "AcnaBrand.h"

namespace acna::lexicon
{
namespace
{
    void styleButton (juce::TextButton& button, juce::Colour on)
    {
        button.setColour (juce::TextButton::buttonColourId, theme::panelAlt);
        button.setColour (juce::TextButton::buttonOnColourId, on);
        button.setColour (juce::TextButton::textColourOffId, theme::textDim);
        button.setColour (juce::TextButton::textColourOnId, theme::ink);
    }

    void styleSlider (juce::Slider& slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 18);
        slider.setNumDecimalPlacesToDisplay (2);
        slider.setColour (juce::Slider::textBoxTextColourId, theme::text);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, theme::inset);
        slider.setColour (juce::Slider::textBoxOutlineColourId, theme::line);
    }
}

LexiconEditor::LexiconEditor (LexiconProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (860, 560, 1500, 1000);
    setSize (1060, 680);

    for (auto* button : { &loadButton, &demoButton, &clearButton, &savePackButton, &loadPackButton })
    {
        styleButton (*button, theme::accent);
        addAndMakeVisible (*button);
    }

    styleButton (demoButton, theme::secondary);
    styleButton (clearButton, theme::danger);
    styleButton (savePackButton, theme::accentSoft);
    styleButton (loadPackButton, theme::secondary);

    loadButton.onClick = [this] { chooseCorpus(); };
    demoButton.onClick = [this]
    {
        processor.loadDemoCorpus();
        refreshLabels();
        repaint();
    };
    clearButton.onClick = [this]
    {
        processor.clearCorpus();
        refreshLabels();
        repaint();
    };
    targetLabel.setText ("TARGET", juce::dontSendNotification);
    targetLabel.setFont (theme::monoFont (8.0f));
    targetLabel.setColour (juce::Label::textColourId, theme::textDim);
    targetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (targetLabel);
    targetBox.addItemList ({ "INPUT", "SIDECHAIN" }, 1);
    targetBox.setColour (juce::ComboBox::backgroundColourId, theme::panelAlt);
    targetBox.setColour (juce::ComboBox::textColourId, theme::text);
    targetBox.setColour (juce::ComboBox::outlineColourId, theme::line);
    targetBox.setColour (juce::ComboBox::arrowColourId, theme::accent);
    addAndMakeVisible (targetBox);
    targetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, "target", targetBox);

    savePackButton.onClick = [this] { choosePackToSave(); };
    loadPackButton.onClick = [this] { choosePackToLoad(); };

    struct Knob
    {
        juce::Slider& slider;
        juce::Label& label;
        const char* text;
        const char* id;
        std::unique_ptr<Attachment>& attachment;
    };

    const std::array<Knob, 5> knobs {{
        { mixSlider, mixLabel, "MATCH / MIX", "mix", mixAttachment },
        { noveltySlider, noveltyLabel, "NOVELTY", "novelty", noveltyAttachment },
        { crossfadeSlider, crossfadeLabel, "CROSSFADE", "crossfade", crossfadeAttachment },
        { toneSlider, toneLabel, "TONE", "tone", toneAttachment },
        { outputSlider, outputLabel, "OUTPUT", "output", outputAttachment }
    }};

    for (const auto& knob : knobs)
    {
        styleSlider (knob.slider);
        knob.label.setText (knob.text, juce::dontSendNotification);
        knob.label.setFont (theme::monoFont (9.0f));
        knob.label.setColour (juce::Label::textColourId, theme::textDim);
        knob.label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob.slider);
        addAndMakeVisible (knob.label);
        knob.attachment = std::make_unique<Attachment> (processor.parameters, knob.id,
                                                         knob.slider);
        knob.slider.setNumDecimalPlacesToDisplay (2);
        knob.slider.textFromValueFunction = [] (double value)
        {
            return juce::String (value, 2);
        };
        knob.slider.valueFromTextFunction = [] (const juce::String& text)
        {
            return text.getDoubleValue();
        };
        knob.slider.setValue (knob.slider.getValue(), juce::sendNotificationSync);
    }

    for (auto* label : { &statsLabel, &matchLabel, &corpusLabel })
    {
        label->setFont (theme::monoFont (9.0f));
        label->setColour (juce::Label::textColourId, theme::textDim);
        label->setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (*label);
    }

    corpusLabel.setFont (theme::displayFont (14.0f));
    corpusLabel.setColour (juce::Label::textColourId, theme::text);
    matchLabel.setColour (juce::Label::textColourId, theme::accent);

    refreshLabels();
    startTimerHz (10);
}

LexiconEditor::~LexiconEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LexiconEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::bg);

    if (acna::brandtheme::palette().technical)
    {
        auto tech = getLocalBounds().toFloat();
        acna::brandtheme::drawTechnicalGrid (g, tech, theme::line, 26.0f, 0.25f);
        acna::brandtheme::drawCalibrationMarks (g, tech.removeFromBottom (18.0f),
                                                theme::textDim, 36, 0.5f);
    }

    auto header = getLocalBounds().removeFromTop (72);
    g.setColour (theme::panel);
    g.fillRect (header);
    g.setColour (theme::line);
    g.drawHorizontalLine (header.getBottom() - 1, 0.0f, (float) getWidth());
    g.setColour (theme::accent);
    g.fillRect (20.0f, 63.0f, 80.0f, 2.0f);

    acna::brand::drawMark (g, juce::Rectangle<float> (20.0f, 14.0f, 26.0f, 26.0f),
                           theme::text, theme::accent);

    g.setFont (theme::monoFont (7.5f));
    g.setColour (theme::textDim);
    g.drawText ("ACNA AUDIO", 56, 10, 240, 10, juce::Justification::centredLeft, false);

    g.setFont (theme::displayFont (25.0f));
    g.setColour (theme::text);
    g.drawText ("LEXICON", 56, 20, 300, 28, juce::Justification::centredLeft, false);

    g.setFont (theme::monoFont (8.0f));
    g.setColour (theme::textOff);
    g.drawText ("CORPUS RESYNTHESIS INSTRUMENT", 58, 47, 380, 12,
                juce::Justification::centredLeft, false);

    auto content = getLocalBounds().withTrimmedTop (72).reduced (16);
    auto right = content.removeFromRight (310);
    content.removeFromRight (12);

    const int mapHeight = juce::jmax (260, (int) (content.getHeight() * 0.66f));
    auto mapPanel = content.removeFromTop (mapHeight);
    content.removeFromTop (10);
    auto infoPanel = content;

    auto drawPanel = [&] (juce::Rectangle<int> r, const juce::String& title, juce::Colour edge)
    {
        g.setColour (theme::panel);
        g.fillRoundedRectangle (r.toFloat(), 5.0f);
        g.setColour (theme::line);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 5.0f, 1.0f);
        g.setColour (edge);
        g.fillRect (r.getX() + 10, r.getY(), 2, 22);
        g.setFont (theme::monoFont (9.0f));
        g.drawText (title, r.getX() + 20, r.getY() + 4, r.getWidth() - 30, 14,
                    juce::Justification::centredLeft, false);
    };

    drawPanel (mapPanel, "CORPUS MAP", theme::accent);
    drawPanel (infoPanel, "RESYNTHESIS", theme::secondary);
    drawPanel (right, "PERFORMANCE", theme::warning);

    {
        auto note = infoBounds;
        note.removeFromTop (48);
        g.setFont (theme::monoFont (8.0f));
        g.setColour (theme::textOff);
        g.drawFittedText ("TARGET   LIVE INPUT\nBLOCK    2048 / HOP 1024\nSEARCH   MFCC + SPECTRAL",
                          note.reduced (2, 0), juce::Justification::topLeft, 3);
    }

    g.setColour (theme::line.withAlpha (0.55f));
    for (int x = mapBounds.getX(); x <= mapBounds.getRight(); x += 28)
        g.drawVerticalLine (x, (float) mapBounds.getY(), (float) mapBounds.getBottom());
    for (int y = mapBounds.getY(); y <= mapBounds.getBottom(); y += 28)
        g.drawHorizontalLine (y, (float) mapBounds.getX(), (float) mapBounds.getRight());

    const auto points = processor.getMapPoints();
    const int last = processor.getLastMatch();

    if (points.empty())
    {
        g.setFont (theme::uiFont (11.0f));
        g.setColour (theme::textOff);
        g.drawText ("LOAD A FOLDER TO BUILD A CORPUS", mapBounds,
                    juce::Justification::centred, false);
    }
    else
    {
        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto& point = points[(size_t) i];
            const float x = (float) mapBounds.getX() + point[0] * (float) mapBounds.getWidth();
            const float y = (float) mapBounds.getY() + (1.0f - point[1]) * (float) mapBounds.getHeight();
            const bool matched = i == last;
            g.setColour (matched ? theme::accent : theme::secondary.withAlpha (0.55f));
            g.fillEllipse (x - (matched ? 3.5f : 1.8f), y - (matched ? 3.5f : 1.8f),
                           matched ? 7.0f : 3.6f, matched ? 7.0f : 3.6f);
        }
    }

    g.setFont (theme::monoFont (8.0f));
    g.setColour (theme::textOff);
    g.drawText ("MFCC 01 / MFCC 02 PROJECTION", mapBounds.getX(), mapBounds.getBottom() - 14,
                mapBounds.getWidth(), 12, juce::Justification::centredRight, false);
}

void LexiconEditor::resized()
{
    auto content = getLocalBounds().withTrimmedTop (72).reduced (16);
    auto right = content.removeFromRight (310);
    content.removeFromRight (12);

    const int mapHeight = juce::jmax (260, (int) (content.getHeight() * 0.66f));
    auto mapPanel = content.removeFromTop (mapHeight);
    content.removeFromTop (10);
    auto infoPanel = content;

    mapBounds = mapPanel.reduced (12);
    mapBounds.removeFromTop (24);
    infoBounds = infoPanel.reduced (12);
    infoBounds.removeFromTop (24);

    auto buttonRow = right.removeFromTop (38);
    loadButton.setBounds (buttonRow.removeFromLeft (140));
    buttonRow.removeFromLeft (8);
    demoButton.setBounds (buttonRow.removeFromLeft (72));
    buttonRow.removeFromLeft (8);
    clearButton.setBounds (buttonRow.removeFromLeft (72));

    auto packRow = right.removeFromTop (34);
    savePackButton.setBounds (packRow.removeFromLeft (140));
    packRow.removeFromLeft (8);
    loadPackButton.setBounds (packRow.removeFromLeft (140));

    auto targetRow = right.removeFromTop (32);
    targetLabel.setBounds (targetRow.removeFromLeft (70));
    targetBox.setBounds (targetRow.removeFromLeft (180).reduced (0, 3));

    right.removeFromTop (8);
    const int knobW = (right.getWidth() - 10) / 2;
    const int knobH = 112;

    auto row1 = right.removeFromTop (knobH);
    auto mixArea = row1.removeFromLeft (knobW);
    row1.removeFromLeft (10);
    auto noveltyArea = row1;

    auto row2 = right.removeFromTop (knobH);
    auto fadeArea = row2.removeFromLeft (knobW);
    row2.removeFromLeft (10);
    auto toneArea = row2;

    auto row3 = right.removeFromTop (knobH);
    auto outputArea = row3.removeFromLeft (knobW);

    auto layoutKnob = [] (juce::Slider& slider, juce::Label& label, juce::Rectangle<int> area)
    {
        label.setBounds (area.removeFromTop (16));
        slider.setBounds (area.reduced (3, 0));
    };

    layoutKnob (mixSlider, mixLabel, mixArea);
    layoutKnob (noveltySlider, noveltyLabel, noveltyArea);
    layoutKnob (crossfadeSlider, crossfadeLabel, fadeArea);
    layoutKnob (toneSlider, toneLabel, toneArea);
    layoutKnob (outputSlider, outputLabel, outputArea);

    right.removeFromTop (8);
    auto statsArea = right.removeFromTop (26);
    statsLabel.setBounds (statsArea);

    auto info = infoBounds;
    corpusLabel.setBounds (info.removeFromTop (22));
    statsLabel.setBounds (statsArea);
    matchLabel.setBounds (info.removeFromTop (18));
}

bool LexiconEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        theme::refreshBrandPalette();
        lnf.refreshColours();
        sendLookAndFeelChange();
        repaint();
        return true;
    }
    return false;
}

void LexiconEditor::timerCallback()
{
    refreshLabels();
    repaint();
}

void LexiconEditor::refreshLabels()
{
    const bool loading = processor.isLoading();
    loadButton.setEnabled (! loading);

    if (loading)
    {
        corpusLabel.setText ("BUILDING CORPUS", juce::dontSendNotification);
        statsLabel.setText ("ANALYSING " + juce::String (juce::roundToInt (processor.getLoadProgress() * 100.0f)) + "%",
                            juce::dontSendNotification);
        matchLabel.setText ("MATCH --", juce::dontSendNotification);
        return;
    }

    const auto stats = processor.getStats();
    const int match = processor.getLastMatch();
    const auto error = processor.getLoadError();

    if (error.isNotEmpty() && error != lastLoadError)
    {
        lastLoadError = error;
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                "ACNA LEXICON", error);
    }
    else if (error.isEmpty())
    {
        lastLoadError.clear();
    }

    corpusLabel.setText (stats.loaded ? stats.name : "NO CORPUS", juce::dontSendNotification);
    statsLabel.setText (stats.loaded
                            ? juce::String (stats.blocks) + " BLOCKS / "
                                  + juce::String (stats.files) + " FILES"
                            : "LOAD A FOLDER OR USE DEMO",
                        juce::dontSendNotification);
    matchLabel.setText (match >= 0
                            ? "MATCH " + juce::String (match).paddedLeft ('0', 4)
                                  + " / " + juce::String (juce::jmax (0, stats.blocks)).paddedLeft ('0', 4)
                            : "MATCH --",
                        juce::dontSendNotification);
}

void LexiconEditor::chooseCorpus()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a folder of short samples",
                                                   juce::File(), "*");

    chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& result)
                          {
                              const auto folder = result.getResult();
                              if (! folder.isDirectory())
                                  return;

                              processor.startCorpusLoad (folder);
                              refreshLabels();
                              repaint();
                          });
}
void LexiconEditor::choosePackToSave()
{
    auto folder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                      .getChildFile ("ACNA Audio")
                      .getChildFile ("LEXICON");
    folder.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Save corpus pack",
                                                   folder.getChildFile ("corpus.acnalex"),
                                                   "*.acnalex");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& result)
                          {
                              auto file = result.getResult();
                              if (file == juce::File())
                                  return;
                              if (! file.hasFileExtension ("acnalex"))
                                  file = file.withFileExtension ("acnalex");

                              juce::String error;
                              if (! processor.saveCorpusPack (file, error))
                                  juce::AlertWindow::showMessageBoxAsync (
                                      juce::MessageBoxIconType::WarningIcon,
                                      "ACNA LEXICON", error);
                          });
}

void LexiconEditor::choosePackToLoad()
{
    chooser = std::make_unique<juce::FileChooser> ("Load corpus pack", juce::File(),
                                                   "*.acnalex");

    chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& result)
                          {
                              const auto file = result.getResult();
                              if (! file.existsAsFile())
                                  return;

                              juce::String error;
                              if (! processor.loadCorpusPack (file, error))
                              {
                                  juce::AlertWindow::showMessageBoxAsync (
                                      juce::MessageBoxIconType::WarningIcon,
                                      "ACNA LEXICON", error);
                                  return;
                              }

                              refreshLabels();
                              repaint();
                          });
}
} // namespace acna::lexicon



