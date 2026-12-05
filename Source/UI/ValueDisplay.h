#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "AcnaKit.h"
#include "Theme.h"

namespace acna::lexicon
{
/** A small hardware readout: inset well + monospaced value. */
class ValueDisplay final : public juce::Label
{
public:
    ValueDisplay()
    {
        setInterceptsMouseClicks (false, false);
        setJustificationType (juce::Justification::centred);
        setFont (theme::monoFont (9.0f));
        setColour (juce::Label::textColourId, theme::text);
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        if (bounds.isEmpty())
            return;

        g.setColour (theme::inset);
        g.fillRoundedRectangle (bounds, 3.0f);

        auto& kit = acna::kit::Kit::get();
        if (kit.image (acna::kit::Id::Well).isValid())
            kit.drawFrame (g, acna::kit::Id::Well, bounds, 9);
        else
        {
            g.setColour (theme::line);
            g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
        }

        g.setColour (isEnabled() ? theme::text : theme::textOff);
        g.setFont (theme::monoFont (9.0f));
        g.drawFittedText (getText(), getLocalBounds().reduced (4, 0),
                          juce::Justification::centred, 1, 0.9f);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ValueDisplay)
};
} // namespace acna::lexicon
