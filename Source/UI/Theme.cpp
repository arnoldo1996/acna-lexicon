#include "UI/Theme.h"

#include "UI/AcnaKit.h"

#include <cmath>

namespace acna::lexicon::theme
{
LexiconLnf::LexiconLnf()
{
    refreshColours();
}

void LexiconLnf::refreshColours()
{
    acna::kit::Kit::get().setFromBrandTheme();
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextButton::buttonColourId, panelAlt);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::TextButton::textColourOffId, textDim);
    setColour (juce::TextButton::textColourOnId, ink);
    setColour (juce::ComboBox::backgroundColourId, panelAlt);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxBackgroundColourId, inset);
    setColour (juce::Slider::textBoxOutlineColourId, line);
    setColour (juce::Slider::thumbColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentDim);
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::TooltipWindow::backgroundColourId, panelAlt);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, line);
}

void LexiconLnf::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                   float pos, float startAngle, float endAngle,
                                   juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    if (size <= 8.0f)
        return;

    auto& kit = acna::kit::Kit::get();
    const auto& knob = kit.image (acna::kit::Id::KnobLarge);

    if (! knob.isValid())
    {
        LookAndFeel_V4::drawRotarySlider (g, x, y, width, height, pos,
                                           startAngle, endAngle, slider);
        return;
    }

    juce::Path shadowPath;
    const auto knobBounds = bounds.withSizeKeepingCentre (size, size);
    shadowPath.addEllipse (knobBounds.withSizeKeepingCentre (size * 0.86f, size * 0.86f));
    juce::DropShadow (juce::Colours::black.withAlpha (0.55f),
                      juce::jmax (4, juce::roundToInt (size * 0.07f)),
                      { 0, juce::jmax (2, juce::roundToInt (size * 0.025f)) })
        .drawForPath (g, shadowPath);

    kit.drawSprite (g, acna::kit::Id::KnobLarge, knobBounds);

    const auto centre = knobBounds.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + (endAngle - startAngle) * pos;
    const auto tip = centre + juce::Point<float> (std::sin (angle), -std::cos (angle))
                                 * (radius * 0.55f);

    const bool lightTop = acna::brandtheme::currentMode != acna::brandtheme::Mode::Dark;
    const auto pointer = lightTop ? ink : juce::Colour (0xfff5f5f3);

    g.setColour (juce::Colours::black.withAlpha (lightTop ? 0.25f : 0.55f));
    g.drawLine (centre.x + 1.0f, centre.y + 1.5f, tip.x + 1.0f, tip.y + 1.5f, 3.2f);
    g.setColour (slider.isEnabled() ? pointer : textOff);
    g.drawLine (centre.x, centre.y, tip.x, tip.y, 2.4f);
    g.setColour (slider.isEnabled() ? accent : textOff);
    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (centre));
}

void LexiconLnf::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                       const juce::Colour&, bool highlighted, bool down)
{
    auto& kit = acna::kit::Kit::get();
    const auto id = down ? acna::kit::Id::ButtonDown : acna::kit::Id::ButtonUp;

    if (! kit.image (id).isValid())
    {
        LookAndFeel_V4::drawButtonBackground (g, button, button.findColour (
            juce::TextButton::buttonColourId), highlighted, down);
        return;
    }

    auto r = button.getLocalBounds().toFloat();
    if (r.isEmpty())
        return;

    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 6, { 0, 2 })
        .drawForRectangle (g, r.toNearestInt());

    kit.drawFrame (g, id, r.toFloat(), 14);

    if (highlighted && ! down)
    {
        g.setColour (accent.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 1.0f);
    }

    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (r.reduced (3.0f), 4.0f);
    }
}

void LexiconLnf::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setFont (monoFont (juce::jlimit (8.0f, 11.0f, (float) button.getHeight() * 0.34f)));
    g.setColour (button.getToggleState() ? ink : (button.isEnabled() ? text : textOff));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (5, 1),
                      juce::Justification::centred, 1, 0.9f);
}

void LexiconLnf::drawComboBox (juce::Graphics& g, int width, int height, bool,
                               int, int, int, int, juce::ComboBox& box)
{
    auto& kit = acna::kit::Kit::get();
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);

    if (kit.image (acna::kit::Id::Well).isValid())
        kit.drawFrame (g, acna::kit::Id::Well, r, 12);
    else
        LookAndFeel_V4::drawComboBox (g, width, height, false, 0, 0, 0, 0, box);

    juce::Path arrow;
    const float cx = (float) width - 16.0f;
    const float cy = (float) height * 0.5f;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
    arrow.lineTo (cx, cy + 2.5f);
    arrow.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (box.isEnabled() ? accent : textOff);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

juce::Font LexiconLnf::getLabelFont (juce::Label& label)
{
    return uiFont (juce::jlimit (8.0f, 15.0f, (float) label.getHeight() * 0.62f));
}

juce::Font LexiconLnf::getTextButtonFont (juce::TextButton&, int height)
{
    return monoFont (juce::jlimit (8.0f, 11.0f, (float) height * 0.34f));
}
} // namespace acna::lexicon::theme


