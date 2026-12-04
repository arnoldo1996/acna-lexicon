#include "UI/Theme.h"

#include <cmath>

namespace acna::lexicon::theme
{
LexiconLnf::LexiconLnf()
{
    refreshColours();
}

void LexiconLnf::refreshColours()
{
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
    const auto centre = bounds.getCentre();
    const float radius = size * 0.5f - 5.0f;
    if (radius <= 2.0f)
        return;

    g.setColour (inset);
    g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
    g.setColour (line);
    g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), 1.0f);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         startAngle, endAngle, true);
    g.setColour (lineStrong.withAlpha (0.55f));
    g.strokePath (track, juce::PathStrokeType (2.0f));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         startAngle, startAngle + (endAngle - startAngle) * pos, true);
    g.setColour (slider.isEnabled() ? accent : textOff);
    g.strokePath (value, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    const float angle = startAngle + (endAngle - startAngle) * pos;
    const auto inner = centre + juce::Point<float> (std::sin (angle), -std::cos (angle)) * (radius * 0.62f);
    g.setColour (text);
    g.drawLine (centre.x, centre.y, inner.x, inner.y, 2.2f);
    g.setColour (accent);
    g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre (centre));
}

void LexiconLnf::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                       const juce::Colour&, bool highlighted, bool down)
{
    const bool on = button.getToggleState();
    const auto onColour = button.findColour (juce::TextButton::buttonOnColourId);
    const auto base = on ? onColour
                         : (down ? panelAlt.brighter (0.10f)
                                 : (highlighted ? panelAlt.brighter (0.05f) : panelAlt));
    const auto edge = on ? onColour.brighter (0.35f) : (highlighted ? lineStrong : line);

    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (base);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void LexiconLnf::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setFont (monoFont (juce::jlimit (8.0f, 11.0f, (float) button.getHeight() * 0.34f)));
    g.setColour (button.getToggleState() ? ink : (button.isEnabled() ? textDim : textOff));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (5, 1),
                      juce::Justification::centred, 1, 0.9f);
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
