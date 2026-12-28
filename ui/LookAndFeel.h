#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/** Shared house style. Nothing in this namespace knows about formants — it is the same
    palette, type scale and control anatomy every plugin here uses, kept in one file so it
    can be lifted into a shared library without edits. */
namespace sui
{
namespace col
{
inline constexpr juce::uint32 background = 0xff2c3d50;
inline constexpr juce::uint32 panel      = 0xff3b4f66;
inline constexpr juce::uint32 panelEdge  = 0xff54697f;
inline constexpr juce::uint32 divider    = 0xff46596e;
inline constexpr juce::uint32 accent     = 0xff6bdd97;
inline constexpr juce::uint32 onAccent   = 0xff12211a;
inline constexpr juce::uint32 heading    = 0xff6fc5e8;
inline constexpr juce::uint32 warn       = 0xfff0705a;
inline constexpr juce::uint32 text       = 0xffeef4f8;
inline constexpr juce::uint32 mid        = 0xffa7bac9;
inline constexpr juce::uint32 dim        = 0xff7f93a5;
inline constexpr juce::uint32 track      = 0xff26323f;
inline constexpr juce::uint32 knobFace   = 0xff485d73;
inline constexpr juce::uint32 knobTop    = 0xff5a7189;
inline constexpr juce::uint32 knobBot    = 0xff374a5d;
inline constexpr juce::uint32 knobEdge   = 0xff22303e;
inline constexpr juce::uint32 pointer    = 0xffe2ecf3;
}

inline constexpr float kRotaryStart = juce::MathConstants<float>::pi * 1.25f;
inline constexpr float kRotaryEnd   = juce::MathConstants<float>::pi * 2.75f;
inline constexpr float kKnobArcThickness = 3.5f;
/** Margin the knob keeps outside its value arc, so a decoration ring still fits. */
inline constexpr float kKnobInset = 7.0f;
inline constexpr float kCorner    = 3.0f;
inline constexpr float kSwitchGap = 3.0f;

/** Per-element accent. A control inherits the nearest ancestor that carries one, so a
    palette tile can recolour everything inside it without the look and feel knowing what
    a tile is. `col::accent` is the answer when nothing overrides it. */
void         setAccent (juce::Component&, juce::Colour);
juce::Colour accentOf  (const juce::Component&);

/** Hue ramp in the house accent's own saturation and brightness, so an element accent
    still reads as part of the palette rather than as a foreign colour. */
juce::Colour accentRamp (float t);

/** Text colour that sits on a filled accent of any hue. */
juce::Colour onAccentFor (juce::Colour accent);

/** Point height, not JUCE height, so the sizes match the design sheet one to one. */
juce::Font uiFont (float pt, bool bold = false);
juce::Font monoFont (float pt);

/** Radius of the value arc a knob of these bounds draws, so callers can ring it. */
float knobArcRadius (juce::Rectangle<int> bounds);

void strokeArc (juce::Graphics&, juce::Point<float> centre, float radius,
                float fromAngle, float toAngle, float thickness);

float trackedWidth (const juce::Font&, const juce::String&, float tracking);
void  drawTracked (juce::Graphics&, const juce::Font&, const juce::String&,
                   float x, float baseline, float tracking);
void  drawTrackedCentred (juce::Graphics&, const juce::Font&, const juce::String&,
                          float centreX, float baseline, float tracking);

void drawCaption (juce::Graphics&, const juce::String&, float centreX, float baseline);
void drawSectionTitle (juce::Graphics&, const juce::String&, float centreX, float baseline);
void drawPanelTitle (juce::Graphics&, const juce::String&, float x, float baseline);
void drawHint (juce::Graphics&, const juce::String&, float rightX, float baseline);

/** One chip face: accent fill when lit, panel face with a 1 px edge when not. */
void drawSwitchSegment (juce::Graphics&, juce::Rectangle<float>, const juce::String&,
                        bool on, bool enabled, juce::Colour accent);

/** Flat card the plot and the sequence bay sit on. */
void drawCard (juce::Graphics&, juce::Rectangle<float>, float corner = 8.0f);
} // namespace sui

class SilvanskyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SilvanskyLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool down,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawCornerResizer (juce::Graphics&, int width, int height,
                            bool highlighted, bool down) override;

    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};
