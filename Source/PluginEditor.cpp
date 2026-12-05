#include "PluginEditor.h"

#include "AcnaBrand.h"
#include "UI/AcnaKit.h"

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
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setNumDecimalPlacesToDisplay (2);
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
        ValueDisplay& value;
        const char* text;
        const char* id;
        std::unique_ptr<Attachment>& attachment;
    };

    const std::array<Knob, 5> knobs {{
        { mixSlider, mixLabel, mixValue, "MATCH / MIX", "mix", mixAttachment },
        { noveltySlider, noveltyLabel, noveltyValue, "NOVELTY", "novelty", noveltyAttachment },
        { crossfadeSlider, crossfadeLabel, crossfadeValue, "CROSSFADE", "crossfade", crossfadeAttachment },
        { toneSlider, toneLabel, toneValue, "TONE", "tone", toneAttachment },
        { outputSlider, outputLabel, outputValue, "OUTPUT", "output", outputAttachment }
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
        addAndMakeVisible (knob.value);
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
        {
            auto* slider = &knob.slider;
            auto* value = &knob.value;
            knob.slider.onValueChange = [slider, value]
            {
                value->setText (slider->getTextFromValue (slider->getValue()),
                                juce::dontSendNotification);
            };
        }
        knob.value.setText (knob.slider.getTextFromValue (knob.slider.getValue()),
                            juce::dontSendNotification);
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

    const int mapHeight = juce::jmax (260, (int) (content.getHeight() * 0.62f));
    auto mapPanel = content.removeFromTop (mapHeight);
    content.removeFromTop (10);
    auto infoPanel = content;

    auto drawPanel = [&] (juce::Rectangle<int> r, const juce::String& title,
                          juce::Colour edge, bool screws)
    {
        const auto panelRect = r.toFloat();
        juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 10, { 0, 4 })
            .drawForRectangle (g, panelRect.toNearestInt());
        g.setColour (theme::panel);
        g.fillRoundedRectangle (panelRect, 6.0f);
        auto& kit = acna::kit::Kit::get();
        if (kit.image (acna::kit::Id::Panel).isValid())
            kit.drawFrame (g, acna::kit::Id::Panel, panelRect, 26);
        else
        {
            g.setColour (theme::line);
            g.drawRoundedRectangle (panelRect.reduced (0.5f), 6.0f, 1.0f);
        }

        if (screws && kit.image (acna::kit::Id::Screw).isValid())
        {
            const float s = 9.0f;
            kit.drawSprite (g, acna::kit::Id::Screw,
                            { panelRect.getRight() - s - 8.0f, panelRect.getY() + 8.0f, s, s },
                            0.85f);
            kit.drawSprite (g, acna::kit::Id::Screw,
                            { panelRect.getRight() - s - 8.0f, panelRect.getBottom() - s - 8.0f, s, s },
                            0.85f);
        }

        g.setColour (edge);
        g.fillRect (r.getX() + 14, r.getY() + 13, 2, 18);
        g.setFont (theme::monoFont (9.0f));
        g.drawText (title, r.getX() + 24, r.getY() + 12, r.getWidth() - 34, 14,
                    juce::Justification::centredLeft, false);
    };

    drawPanel (mapPanel, "CORPUS MAP", theme::accent, true);
    drawPanel (infoPanel, "RESYNTHESIS", theme::secondary, false);
    drawPanel (right, "PERFORMANCE", theme::warning, true);

    {
        auto& kit = acna::kit::Kit::get();
        const auto mapWell = mapBounds.toFloat().expanded (10.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 5, { 0, 2 })
            .drawForRectangle (g, mapWell.toNearestInt());
        g.setColour (theme::inset.withAlpha (0.55f));
        g.fillRoundedRectangle (mapWell, 4.0f);
        if (kit.image (acna::kit::Id::Well).isValid())
            kit.drawFrame (g, acna::kit::Id::Well, mapWell, 16);
    }

    {
        auto note = infoBounds;
        note.removeFromTop (48);
        if (! trailBounds.isEmpty())
            note.setWidth (juce::jmax (140, trailBounds.getX() - note.getX() - 12));
        const bool lightSurface = acna::brandtheme::currentMode != acna::brandtheme::Mode::Dark;
        g.setFont (theme::monoFont (8.0f));
        g.setColour (lightSurface ? theme::ink.withAlpha (0.58f) : theme::textOff);
        g.drawFittedText ("TARGET   LIVE INPUT\nBLOCK    2048 / HOP 1024\nSEARCH   MFCC + SPECTRAL",
                          note.reduced (2, 0), juce::Justification::topLeft, 3);
    }

    const bool lightSurface = acna::brandtheme::currentMode != acna::brandtheme::Mode::Dark;
    const auto gridColour = lightSurface ? theme::ink.withAlpha (0.14f)
                                         : theme::line.withAlpha (0.55f);
    g.setColour (gridColour);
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

    if (processor.isLoading())
    {
        const float progress = juce::jlimit (0.0f, 1.0f, processor.getLoadProgress());
        auto bar = juce::Rectangle<float> ((float) mapBounds.getX(),
                                           (float) mapBounds.getBottom() + 3.0f,
                                           (float) mapBounds.getWidth(), 3.0f);
        g.setColour (theme::inset);
        g.fillRoundedRectangle (bar, 1.5f);
        g.setColour (theme::accent);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * progress), 1.5f);
    }

    g.setFont (theme::monoFont (8.0f));
    g.setColour (lightSurface ? theme::ink.withAlpha (0.55f) : theme::textOff);
    g.drawText ("MFCC 01 / MFCC 02 PROJECTION", mapBounds.getX(), mapBounds.getBottom() - 14,
                mapBounds.getWidth(), 12, juce::Justification::centredRight, false);

    drawMatchTrail (g);
}

void LexiconEditor::drawMatchTrail (juce::Graphics& g)
{
    if (trailBounds.isEmpty() || trailLabelBounds.isEmpty())
        return;

    const bool lightSurface = acna::brandtheme::currentMode != acna::brandtheme::Mode::Dark;

    g.setFont (theme::monoFont (7.5f));
    g.setColour (theme::textDim);
    g.drawText ("MATCH TRAIL", trailLabelBounds, juce::Justification::centredLeft, false);
    g.drawText ("RECENT 64", trailLabelBounds, juce::Justification::centredRight, false);

    auto r = trailBounds.toFloat();
    g.setColour (theme::inset);
    g.fillRoundedRectangle (r, 3.0f);

    auto& kit = acna::kit::Kit::get();
    if (kit.image (acna::kit::Id::Screen).isValid())
        kit.drawFrame (g, acna::kit::Id::Screen, r, 10);

    auto inner = r.reduced (10.0f, 6.0f);
    if (inner.getHeight() < 10.0f || inner.getWidth() < 40.0f)
        return;

    g.setColour (lightSurface ? theme::ink.withAlpha (0.10f)
                              : theme::line.withAlpha (0.35f));
    for (int i = 1; i < 4; ++i)
    {
        const float y = inner.getY() + inner.getHeight() * (float) i / 4.0f;
        g.drawHorizontalLine (juce::roundToInt (y), inner.getX(), inner.getRight());
    }

    if (trailCount == 0)
    {
        g.setFont (theme::monoFont (7.0f));
        g.setColour (lightSurface ? theme::ink.withAlpha (0.35f) : theme::textOff);
        g.drawText ("AWAITING MATCHES", inner, juce::Justification::centred, false);
        return;
    }

    const int blocks = juce::jmax (1, processor.getStats().blocks);
    juce::Path line;
    juce::Point<float> lastPoint;
    bool havePoint = false;

    for (int i = 0; i < trailCount; ++i)
    {
        const int slot = (trailHead - trailCount + i + trailSize * 2) % trailSize;
        const int index = matchTrail[(size_t) slot];
        if (index < 0)
            continue;

        const float x = inner.getX() + (trailCount > 1
                                            ? (float) i / (float) (trailCount - 1)
                                            : 0.5f) * inner.getWidth();
        const float norm = juce::jlimit (0.0f, 1.0f,
                                         (float) index / (float) juce::jmax (1, blocks - 1));
        const float y = inner.getBottom()
                        - (0.10f + 0.80f * norm) * inner.getHeight();

        if (! havePoint)
        {
            line.startNewSubPath (x, y);
            havePoint = true;
        }
        else
        {
            line.lineTo (x, y);
        }

        const bool newest = i == trailCount - 1;
        g.setColour (theme::accent.withAlpha (newest ? 0.65f : 0.20f));
        g.drawVerticalLine (juce::roundToInt (x), y, inner.getBottom());
        lastPoint = { x, y };
    }

    g.setColour (theme::accent.withAlpha (0.85f));
    g.strokePath (line, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    g.setColour (theme::accent.withAlpha (0.18f));
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (lastPoint));
    g.setColour (theme::accent);
    g.fillEllipse (juce::Rectangle<float> (3.6f, 3.6f).withCentre (lastPoint));
}

void LexiconEditor::resized()
{
    auto content = getLocalBounds().withTrimmedTop (72).reduced (16);
    auto right = content.removeFromRight (310);
    content.removeFromRight (12);

    const int mapHeight = juce::jmax (260, (int) (content.getHeight() * 0.62f));
    auto mapPanel = content.removeFromTop (mapHeight);
    content.removeFromTop (10);
    auto infoPanel = content;

    mapBounds = mapPanel.reduced (20);
    mapBounds.removeFromTop (26);
    mapBounds.removeFromBottom (6);
    infoBounds = infoPanel.reduced (20);
    infoBounds.removeFromTop (30);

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

    right.removeFromTop (10);

    auto statsArea = right.removeFromBottom (24);
    right.removeFromBottom (14);

    const int knobW = (right.getWidth() - 10) / 2;
    const int rowGap = 10;
    const int rowH = juce::jmax (96, (right.getHeight() - 2 * rowGap) / 3);

    auto row1 = right.removeFromTop (rowH);
    auto mixArea = row1.removeFromLeft (knobW);
    row1.removeFromLeft (10);
    auto noveltyArea = row1;
    right.removeFromTop (rowGap);

    auto row2 = right.removeFromTop (rowH);
    auto fadeArea = row2.removeFromLeft (knobW);
    row2.removeFromLeft (10);
    auto toneArea = row2;
    right.removeFromTop (rowGap);

    auto row3 = right.removeFromTop (rowH);
    auto outputArea = row3.removeFromLeft (knobW);

    auto layoutKnob = [] (juce::Slider& slider, juce::Label& label,
                          ValueDisplay& value, juce::Rectangle<int> area)
    {
        label.setBounds (area.removeFromTop (16));
        auto valueArea = area.removeFromBottom (22);
        value.setBounds (valueArea.withSizeKeepingCentre (68, 20));
        area.removeFromBottom (6);
        slider.setBounds (area.reduced (3, 0));
    };

    layoutKnob (mixSlider, mixLabel, mixValue, mixArea);
    layoutKnob (noveltySlider, noveltyLabel, noveltyValue, noveltyArea);
    layoutKnob (crossfadeSlider, crossfadeLabel, crossfadeValue, fadeArea);
    layoutKnob (toneSlider, toneLabel, toneValue, toneArea);
    layoutKnob (outputSlider, outputLabel, outputValue, outputArea);

    statsLabel.setBounds (statsArea);

    auto info = infoBounds;
    corpusLabel.setBounds (info.removeFromTop (22));
    matchLabel.setBounds (info.removeFromTop (18));
    info.removeFromTop (6);

    auto trailArea = info.removeFromRight (juce::jmax (260, info.getWidth() - 230));
    trailArea.removeFromTop (4);
    trailLabelBounds = trailArea.removeFromTop (12);
    trailBounds = trailArea.reduced (2, 0);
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
        trailCount = 0;
        trailHead = 0;
        lastTrailMatch = -1;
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

    if (! stats.loaded)
    {
        trailCount = 0;
        trailHead = 0;
        lastTrailMatch = -1;
    }
    else if (match != lastTrailMatch)
    {
        lastTrailMatch = match;
        if (match >= 0)
        {
            matchTrail[(size_t) trailHead] = match;
            trailHead = (trailHead + 1) % trailSize;
            trailCount = juce::jmin (trailSize, trailCount + 1);
        }
    }

    auto refreshValue = [] (juce::Slider& slider, ValueDisplay& value)
    {
        value.setText (slider.getTextFromValue (slider.getValue()),
                       juce::dontSendNotification);
    };
    refreshValue (mixSlider, mixValue);
    refreshValue (noveltySlider, noveltyValue);
    refreshValue (crossfadeSlider, crossfadeValue);
    refreshValue (toneSlider, toneValue);
    refreshValue (outputSlider, outputValue);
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





