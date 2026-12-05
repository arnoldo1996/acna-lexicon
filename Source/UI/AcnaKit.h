#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

#include "AcnaBrandTheme.h"

namespace acna::kit
{
enum class Id
{
    KnobLarge = 0,
    KnobMedium,
    KnobSmall,
    Panel,
    Well,
    Screen,
    ButtonUp,
    ButtonDown,
    FaderTrack,
    FaderCap,
    LedOn,
    LedOff,
    Screw,
    Count
};

enum class Set
{
    Dark = 0,
    Light,
    Technical
};

class Kit
{
public:
    static Kit& get();

    void setFromBrandTheme();
    Set getSet() const noexcept { return currentSet; }

    const juce::Image& image (Id id) const;
    int sourceSlice (Id id) const noexcept;

    void drawSprite (juce::Graphics&, Id, juce::Rectangle<float> destination,
                     float opacity = 1.0f) const;

    void drawFrame (juce::Graphics&, Id, juce::Rectangle<float> destination,
                    int destinationSlice, float opacity = 1.0f) const;

    static void drawNineSlice (juce::Graphics&, const juce::Image&,
                               juce::Rectangle<float> destination,
                               int sourceSlice, int destinationSlice,
                               float opacity = 1.0f);

private:
    Kit() = default;

    void load (Set);
    static Set fromMode (acna::brandtheme::Mode);

    Set currentSet = Set::Dark;
    std::array<juce::Image, (size_t) Id::Count> images;
    bool loaded = false;
};

/** Shared hardware knob used by product look-and-feels. Returns false if the
    kit is unavailable so the caller can keep its vector fallback. */
bool drawStandardKnob (juce::Graphics&, int x, int y, int width, int height,
                       float sliderPos, float startAngle, float endAngle, juce::Slider&);

/** Shared hardware button background. Returns false if the kit is unavailable. */
bool drawStandardButton (juce::Graphics&, juce::Button&, bool highlighted, bool down);
} // namespace acna::kit

