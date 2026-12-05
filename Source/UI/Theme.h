#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "AcnaBrandTheme.h"

namespace acna::lexicon::theme
{
inline juce::Colour bg          { 0xff0e0e0f };
inline juce::Colour panel       { 0xff1b1b1d };
inline juce::Colour panelAlt    { 0xff252525 };
inline juce::Colour inset       { 0xff09090a };
inline juce::Colour line        { 0xff3a3a3d };
inline juce::Colour lineStrong  { 0xff4a4a4d };
inline juce::Colour text        { 0xfff5f5f3 };
inline juce::Colour textDim     { 0xffa7a7a2 };
inline juce::Colour textOff     { 0xff6e6e6b };
inline juce::Colour ink         { 0xff141414 };

inline juce::Colour accent      { 0xffa3501e };
inline juce::Colour accentDim   { 0xff6e3614 };
inline juce::Colour accentSoft  { 0xffd07a45 };
inline juce::Colour secondary   { 0xff5e5a8a };
inline juce::Colour warning     { 0xffd9a441 };
inline juce::Colour success     { 0xff6faf7a };
inline juce::Colour danger      { 0xffb4453b };

inline void refreshBrandPalette()
{
    const auto& p = acna::brandtheme::palette();
    bg = p.background;
    panel = p.surface;
    panelAlt = p.surfaceAlt;
    inset = p.inset;
    line = p.border;
    lineStrong = p.borderStrong;
    text = p.text;
    textDim = p.textMuted;
    textOff = p.textFaint;
    ink = p.ink;
    accent = p.accent;
    accentDim = p.accentDim;
    accentSoft = p.accentSoft;
    secondary = p.secondary;
    warning = p.warning;
    success = p.success;
    danger = p.danger;
}

inline struct BrandThemeInit
{
    BrandThemeInit()
    {
        acna::brandtheme::initProduct (acna::brandtheme::Product::Default);
        refreshBrandPalette();
        acna::brandtheme::addListener ([] { refreshBrandPalette(); });
    }
} brandThemeInit;

struct BrandPaletteBootstrap
{
    BrandPaletteBootstrap() { refreshBrandPalette(); }
};

inline juce::Font displayFont (float size, bool bold = true)
{
    return juce::Font (juce::FontOptions ("Bahnschrift", size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font uiFont (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Segoe UI", size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font monoFont (float size)
{
    return juce::Font (juce::FontOptions ("Consolas", size, juce::Font::plain));
}

class LexiconLnf final : public juce::LookAndFeel_V4
{
public:
    LexiconLnf();

    void refreshColours();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
};
} // namespace acna::lexicon::theme
