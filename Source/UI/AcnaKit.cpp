#include "UI/AcnaKit.h"

#include "BinaryData.h"

namespace acna::kit
{
namespace
{
    struct AssetRef
    {
        const char* data = nullptr;
        int size = 0;
        int slice = 0;
    };

    struct ThemeRefs
    {
        AssetRef knobLarge, knobMedium, knobSmall, panel, well, screen;
        AssetRef buttonUp, buttonDown, faderTrack, faderCap, ledOn, ledOff, screw;
    };

    const ThemeRefs& refsFor (Set set)
    {
        static const ThemeRefs dark {
            { BinaryData::dark_knob_large_png,  BinaryData::dark_knob_large_pngSize,  0 },
            { BinaryData::dark_knob_medium_png, BinaryData::dark_knob_medium_pngSize, 0 },
            { BinaryData::dark_knob_small_png,  BinaryData::dark_knob_small_pngSize,  0 },
            { BinaryData::dark_panel_png,       BinaryData::dark_panel_pngSize,       96 },
            { BinaryData::dark_well_png,        BinaryData::dark_well_pngSize,        72 },
            { BinaryData::dark_screen_png,      BinaryData::dark_screen_pngSize,      48 },
            { BinaryData::dark_button_up_png,   BinaryData::dark_button_up_pngSize,   40 },
            { BinaryData::dark_button_down_png, BinaryData::dark_button_down_pngSize, 40 },
            { BinaryData::dark_fader_track_png, BinaryData::dark_fader_track_pngSize, 24 },
            { BinaryData::dark_fader_cap_png,   BinaryData::dark_fader_cap_pngSize,   0 },
            { BinaryData::dark_led_on_png,      BinaryData::dark_led_on_pngSize,      0 },
            { BinaryData::dark_led_off_png,     BinaryData::dark_led_off_pngSize,     0 },
            { BinaryData::dark_screw_png,       BinaryData::dark_screw_pngSize,       0 },
        };
        static const ThemeRefs light {
            { BinaryData::light_knob_large_png,  BinaryData::light_knob_large_pngSize,  0 },
            { BinaryData::light_knob_medium_png, BinaryData::light_knob_medium_pngSize, 0 },
            { BinaryData::light_knob_small_png,  BinaryData::light_knob_small_pngSize,  0 },
            { BinaryData::light_panel_png,       BinaryData::light_panel_pngSize,       96 },
            { BinaryData::light_well_png,        BinaryData::light_well_pngSize,        72 },
            { BinaryData::light_screen_png,      BinaryData::light_screen_pngSize,      48 },
            { BinaryData::light_button_up_png,   BinaryData::light_button_up_pngSize,   40 },
            { BinaryData::light_button_down_png, BinaryData::light_button_down_pngSize, 40 },
            { BinaryData::light_fader_track_png, BinaryData::light_fader_track_pngSize, 24 },
            { BinaryData::light_fader_cap_png,   BinaryData::light_fader_cap_pngSize,   0 },
            { BinaryData::light_led_on_png,      BinaryData::light_led_on_pngSize,      0 },
            { BinaryData::light_led_off_png,     BinaryData::light_led_off_pngSize,     0 },
            { BinaryData::light_screw_png,       BinaryData::light_screw_pngSize,       0 },
        };
        static const ThemeRefs technical {
            { BinaryData::technical_knob_large_png,  BinaryData::technical_knob_large_pngSize,  0 },
            { BinaryData::technical_knob_medium_png, BinaryData::technical_knob_medium_pngSize, 0 },
            { BinaryData::technical_knob_small_png,  BinaryData::technical_knob_small_pngSize,  0 },
            { BinaryData::technical_panel_png,       BinaryData::technical_panel_pngSize,       96 },
            { BinaryData::technical_well_png,        BinaryData::technical_well_pngSize,        72 },
            { BinaryData::technical_screen_png,      BinaryData::technical_screen_pngSize,      48 },
            { BinaryData::technical_button_up_png,   BinaryData::technical_button_up_pngSize,   40 },
            { BinaryData::technical_button_down_png, BinaryData::technical_button_down_pngSize, 40 },
            { BinaryData::technical_fader_track_png, BinaryData::technical_fader_track_pngSize, 24 },
            { BinaryData::technical_fader_cap_png,   BinaryData::technical_fader_cap_pngSize,   0 },
            { BinaryData::technical_led_on_png,      BinaryData::technical_led_on_pngSize,      0 },
            { BinaryData::technical_led_off_png,     BinaryData::technical_led_off_pngSize,     0 },
            { BinaryData::technical_screw_png,       BinaryData::technical_screw_pngSize,       0 },
        };

        if (set == Set::Light) return light;
        if (set == Set::Technical) return technical;
        return dark;
    }

    const AssetRef& refFor (const ThemeRefs& refs, Id id)
    {
        switch (id)
        {
            case Id::KnobLarge:  return refs.knobLarge;
            case Id::KnobMedium: return refs.knobMedium;
            case Id::KnobSmall:  return refs.knobSmall;
            case Id::Panel:      return refs.panel;
            case Id::Well:       return refs.well;
            case Id::Screen:     return refs.screen;
            case Id::ButtonUp:   return refs.buttonUp;
            case Id::ButtonDown: return refs.buttonDown;
            case Id::FaderTrack: return refs.faderTrack;
            case Id::FaderCap:   return refs.faderCap;
            case Id::LedOn:      return refs.ledOn;
            case Id::LedOff:     return refs.ledOff;
            case Id::Screw:      return refs.screw;
            case Id::Count:      break;
        }
        return refs.panel;
    }
} // namespace

Kit& Kit::get()
{
    static Kit instance;
    return instance;
}

Set Kit::fromMode (acna::brandtheme::Mode mode)
{
    if (mode == acna::brandtheme::Mode::Light) return Set::Light;
    if (mode == acna::brandtheme::Mode::Technical) return Set::Technical;
    return Set::Dark;
}

void Kit::setFromBrandTheme()
{
    const auto wanted = fromMode (acna::brandtheme::currentMode);
    if (! loaded || wanted != currentSet)
        load (wanted);
}

void Kit::load (Set set)
{
    currentSet = set;
    const auto& refs = refsFor (set);
    for (int i = 0; i < (int) Id::Count; ++i)
    {
        const auto& ref = refFor (refs, (Id) i);
        images[(size_t) i] = ref.data != nullptr && ref.size > 0
                                 ? juce::ImageFileFormat::loadFrom (ref.data, (size_t) ref.size)
                                 : juce::Image();
    }
    loaded = true;
}

const juce::Image& Kit::image (Id id) const
{
    static const juce::Image empty;
    const auto index = (size_t) id;
    if (index >= images.size() || ! loaded)
        return empty;
    return images[index];
}

int Kit::sourceSlice (Id id) const noexcept
{
    const auto& ref = refFor (refsFor (currentSet), id);
    return ref.slice;
}

void Kit::drawNineSlice (juce::Graphics& g, const juce::Image& image,
                         juce::Rectangle<float> destination,
                         int sourceSlice, int destinationSlice,
                         float opacity)
{
    if (! image.isValid() || destination.isEmpty() || opacity <= 0.0f)
        return;

    const int sourceWidth = image.getWidth();
    const int sourceHeight = image.getHeight();
    const int destWidth = juce::roundToInt (destination.getWidth());
    const int destHeight = juce::roundToInt (destination.getHeight());
    if (destWidth <= 0 || destHeight <= 0)
        return;

    const int s = juce::jlimit (0, juce::jmin (sourceWidth, sourceHeight) / 2, sourceSlice);
    const int d = juce::jlimit (0, juce::jmin (destWidth, destHeight) / 2,
                                destinationSlice > 0 ? destinationSlice : s);
    if (s <= 0 || d <= 0)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.setOpacity (opacity);
        g.drawImage (image, destination, juce::RectanglePlacement::stretchToFit, false);
        return;
    }

    const int x = juce::roundToInt (destination.getX());
    const int y = juce::roundToInt (destination.getY());

    const int sw = sourceWidth - 2 * s;
    const int sh = sourceHeight - 2 * s;
    const int dw = destWidth - 2 * d;
    const int dh = destHeight - 2 * d;

    juce::Graphics::ScopedSaveState state (g);
    g.setOpacity (opacity);

    auto piece = [&] (int dx, int dy, int width, int height,
                      int sx, int sy, int sourceW, int sourceH)
    {
        if (width > 0 && height > 0 && sourceW > 0 && sourceH > 0)
            g.drawImage (image, dx, dy, width, height, sx, sy, sourceW, sourceH);
    };

    piece (x, y, d, d, 0, 0, s, s);
    piece (x + destWidth - d, y, d, d, sourceWidth - s, 0, s, s);
    piece (x, y + destHeight - d, d, d, 0, sourceHeight - s, s, s);
    piece (x + destWidth - d, y + destHeight - d, d, d,
           sourceWidth - s, sourceHeight - s, s, s);

    piece (x + d, y, dw, d, s, 0, sw, s);
    piece (x + d, y + destHeight - d, dw, d, s, sourceHeight - s, sw, s);
    piece (x, y + d, d, dh, 0, s, s, sh);
    piece (x + destWidth - d, y + d, d, dh, sourceWidth - s, s, s, sh);
    piece (x + d, y + d, dw, dh, s, s, sw, sh);
}

void Kit::drawSprite (juce::Graphics& g, Id id, juce::Rectangle<float> destination,
                      float opacity) const
{
    const auto& img = image (id);
    if (! img.isValid() || destination.isEmpty())
        return;

    juce::Graphics::ScopedSaveState state (g);
    g.setOpacity (opacity);
    g.drawImage (img, destination, juce::RectanglePlacement::stretchToFit, false);
}

void Kit::drawFrame (juce::Graphics& g, Id id, juce::Rectangle<float> destination,
                     int destinationSlice, float opacity) const
{
    drawNineSlice (g, image (id), destination, sourceSlice (id), destinationSlice, opacity);
}

bool drawStandardKnob (juce::Graphics& g, int x, int y, int width, int height,
                       float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
{
    auto& kit = Kit::get();
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    if (size <= 8.0f)
        return false;

    const bool small = size < 52.0f;
    const auto& knob = kit.image (small ? Id::KnobSmall : Id::KnobLarge);
    if (! knob.isValid())
        return false;

    const auto knobBounds = bounds.withSizeKeepingCentre (size, size);

    juce::Path shadowPath;
    shadowPath.addEllipse (knobBounds.withSizeKeepingCentre (size * 0.86f, size * 0.86f));
    juce::DropShadow (juce::Colours::black.withAlpha (0.55f),
                      juce::jmax (4, juce::roundToInt (size * 0.07f)),
                      { 0, juce::jmax (2, juce::roundToInt (size * 0.025f)) })
        .drawForPath (g, shadowPath);

    kit.drawSprite (g, small ? Id::KnobSmall : Id::KnobLarge, knobBounds);

    const auto& palette = acna::brandtheme::palette();
    const bool darkTop = acna::brandtheme::currentMode == acna::brandtheme::Mode::Dark;
    const auto pointer = darkTop ? palette.text : palette.ink;
    const auto centre = knobBounds.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const auto tip = centre + juce::Point<float> (std::sin (angle), -std::cos (angle))
                                 * (radius * 0.55f);

    g.setColour (juce::Colours::black.withAlpha (darkTop ? 0.55f : 0.25f));
    g.drawLine (centre.x + 1.0f, centre.y + 1.5f, tip.x + 1.0f, tip.y + 1.5f, 3.2f);
    g.setColour (slider.isEnabled() ? pointer : palette.textFaint);
    g.drawLine (centre.x, centre.y, tip.x, tip.y, 2.4f);
    g.setColour (slider.isEnabled() ? palette.accent : palette.textFaint);
    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (centre));
    return true;
}

bool drawStandardButton (juce::Graphics& g, juce::Button& button, bool highlighted, bool down)
{
    auto& kit = Kit::get();
    const auto id = down ? Id::ButtonDown : Id::ButtonUp;
    if (! kit.image (id).isValid())
        return false;

    auto r = button.getLocalBounds().toFloat();
    if (r.isEmpty())
        return false;

    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 6, { 0, 2 })
        .drawForRectangle (g, r.toNearestInt());

    kit.drawFrame (g, id, r, 14);

    const auto& palette = acna::brandtheme::palette();
    if (button.getToggleState())
    {
        g.setColour (palette.accent);
        g.fillRoundedRectangle (r.reduced (6.0f, 5.0f).removeFromBottom (2.0f), 1.0f);
    }

    if (highlighted && ! down)
    {
        g.setColour (palette.accent.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 1.0f);
    }

    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (r.reduced (3.0f), 4.0f);
    }

    return true;
}
} // namespace acna::kit


