#include "LookAndFeel.h"

namespace sui
{
namespace
{
const juce::Identifier kAccentId { "accent" };

void fillKnobFace (juce::Graphics& g, juce::Point<float> centre, float radius)
{
    g.setColour (juce::Colour (col::knobFace));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (col::knobEdge));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
}
} // namespace

void setAccent (juce::Component& c, juce::Colour accent)
{
    c.getProperties().set (kAccentId, (juce::int64) accent.getARGB());
}

juce::Colour accentOf (const juce::Component& c)
{
    for (const auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (const auto* v = p->getProperties().getVarPointer (kAccentId))
            return juce::Colour ((juce::uint32) (juce::int64) *v);

    return juce::Colour (col::accent);
}

juce::Colour accentRamp (float t)
{
    const auto base = juce::Colour (col::accent);
    const float hue = std::fmod (base.getHue() + juce::jlimit (0.0f, 1.0f, t), 1.0f);
    return juce::Colour::fromHSV (hue, base.getSaturation(), base.getBrightness(), 1.0f);
}

juce::Colour onAccentFor (juce::Colour accent)
{
    return accent == juce::Colour (col::accent)
             ? juce::Colour (col::onAccent)
             : accent.withSaturation (0.72f).withBrightness (0.12f);
}

juce::Font uiFont (float pt, bool bold)
{
    auto o = juce::FontOptions().withPointHeight (pt);
    if (bold) o = o.withStyle ("Bold");
    return juce::Font (o);
}

juce::Font monoFont (float pt)
{
    return juce::Font (juce::FontOptions().withName (juce::Font::getDefaultMonospacedFontName())
                                          .withPointHeight (pt));
}

float knobArcRadius (juce::Rectangle<int> bounds)
{
    const auto b = bounds.toFloat().reduced (kKnobInset);
    return juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - kKnobArcThickness * 0.5f;
}

void strokeArc (juce::Graphics& g, juce::Point<float> centre, float radius,
                float fromAngle, float toAngle, float thickness)
{
    if (toAngle - fromAngle < 1.0e-4f) return;
    juce::Path p;
    p.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, fromAngle, toAngle, true);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
}

float trackedWidth (const juce::Font& f, const juce::String& s, float tracking)
{
    return juce::GlyphArrangement::getStringWidth (f, s)
           + tracking * (float) juce::jmax (0, s.length() - 1);
}

void drawTracked (juce::Graphics& g, const juce::Font& f, const juce::String& s,
                  float x, float baseline, float tracking)
{
    g.setFont (f);
    for (int i = 0; i < s.length(); ++i)
    {
        const auto ch = s.substring (i, i + 1);
        g.drawSingleLineText (ch, juce::roundToInt (x), juce::roundToInt (baseline));
        x += juce::GlyphArrangement::getStringWidth (f, ch) + tracking;
    }
}

void drawTrackedCentred (juce::Graphics& g, const juce::Font& f, const juce::String& s,
                         float centreX, float baseline, float tracking)
{
    drawTracked (g, f, s, centreX - trackedWidth (f, s, tracking) * 0.5f, baseline, tracking);
}

void drawCaption (juce::Graphics& g, const juce::String& t, float centreX, float baseline)
{
    g.setFont (uiFont (9.5f));
    g.setColour (juce::Colour (col::mid));
    g.drawSingleLineText (t, juce::roundToInt (centreX), juce::roundToInt (baseline),
                          juce::Justification::horizontallyCentred);
}

void drawSectionTitle (juce::Graphics& g, const juce::String& t, float centreX, float baseline)
{
    g.setColour (juce::Colour (col::heading));
    drawTrackedCentred (g, uiFont (14.0f), t, centreX, baseline, 2.6f);
}

void drawPanelTitle (juce::Graphics& g, const juce::String& t, float x, float baseline)
{
    g.setColour (juce::Colour (col::heading));
    drawTracked (g, uiFont (10.0f), t, x, baseline, 2.4f);
}

void drawHint (juce::Graphics& g, const juce::String& t, float rightX, float baseline)
{
    const auto f = monoFont (7.5f);
    g.setFont (f);
    g.setColour (juce::Colour (col::dim).withAlpha (0.8f));
    g.drawSingleLineText (t, juce::roundToInt (rightX), juce::roundToInt (baseline),
                          juce::Justification::right);
}

void drawSwitchSegment (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t,
                        bool on, bool enabled, juce::Colour accent)
{
    const float alpha = enabled ? 1.0f : 0.45f;

    g.setColour ((on ? accent : juce::Colour (col::panel)).withAlpha (alpha));
    g.fillRoundedRectangle (r, kCorner);

    if (! on)
    {
        g.setColour (juce::Colour (col::panelEdge).withAlpha (alpha));
        g.drawRoundedRectangle (r.reduced (0.5f), kCorner, 1.0f);
    }

    if (t.isEmpty()) return;

    g.setFont (uiFont (8.5f, on));
    g.setColour ((on ? onAccentFor (accent) : juce::Colour (col::mid)).withAlpha (alpha));
    g.drawText (t, r.toNearestInt(), juce::Justification::centred, false);
}

void drawCard (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    g.setColour (juce::Colour (col::track));
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colour (col::panelEdge).withAlpha (0.5f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}
} // namespace sui

using namespace sui;

SilvanskyLookAndFeel::SilvanskyLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (col::background));
    setColour (juce::Label::textColourId,                 juce::Colour (col::text));
    setColour (juce::Label::backgroundWhenEditingColourId, juce::Colour (col::track));
    setColour (juce::Label::textWhenEditingColourId,      juce::Colour (col::text));
    setColour (juce::Label::outlineWhenEditingColourId,   juce::Colour (col::accent));
    setColour (juce::Slider::textBoxTextColourId,         juce::Colour (col::text));
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId,        juce::Colour (col::panel));
    setColour (juce::ComboBox::textColourId,              juce::Colour (col::text));
    setColour (juce::ComboBox::outlineColourId,           juce::Colour (col::panelEdge));
    setColour (juce::ComboBox::arrowColourId,             juce::Colour (col::mid));
    setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (col::panel));
    setColour (juce::PopupMenu::textColourId,             juce::Colour (col::text));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (col::accent));
    setColour (juce::PopupMenu::highlightedTextColourId,  juce::Colour (col::onAccent));
    setColour (juce::TextButton::buttonColourId,          juce::Colour (col::panel));
    setColour (juce::TextButton::buttonOnColourId,        juce::Colour (col::accent));
    setColour (juce::TextButton::textColourOffId,         juce::Colour (col::mid));
    setColour (juce::TextButton::textColourOnId,          juce::Colour (col::onAccent));
    setColour (juce::AlertWindow::backgroundColourId,     juce::Colour (col::background));
    setColour (juce::AlertWindow::textColourId,           juce::Colour (col::text));
    setColour (juce::AlertWindow::outlineColourId,        juce::Colour (col::divider));
    setColour (juce::TextEditor::backgroundColourId,      juce::Colour (col::track));
    setColour (juce::TextEditor::textColourId,            juce::Colour (col::text));
    setColour (juce::TextEditor::highlightColourId,       juce::Colour (col::accent).withAlpha (0.3f));
    setColour (juce::TextEditor::focusedOutlineColourId,  juce::Colour (col::accent));
    setColour (juce::CaretComponent::caretColourId,       juce::Colour (col::accent));
}

void SilvanskyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float startAngle, float endAngle,
                                             juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (kKnobInset);
    const auto centre = bounds.getCentre();
    const float arcR = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f
                       - kKnobArcThickness * 0.5f;
    const float sweep = endAngle - startAngle;
    const float angle = startAngle + sliderPos * sweep;

    // "alert" turns the whole value arc red; the editor publishes the state, the look and
    // feel decides what colour it is
    const auto& props = s.getProperties();
    const auto valueColour = props["alert"] ? juce::Colour (col::warn) : accentOf (s);

    g.setColour (juce::Colour (col::track));
    strokeArc (g, centre, arcR, startAngle, endAngle, kKnobArcThickness);

    if (sliderPos > 0.001f)
    {
        g.setColour (valueColour);
        strokeArc (g, centre, arcR, startAngle, angle, kKnobArcThickness);
    }

    const float bodyR = arcR * 0.77f;
    fillKnobFace (g, centre, bodyR);

    juce::Path pointer;
    pointer.startNewSubPath (centre.x, centre.y - bodyR * 0.22f);
    pointer.lineTo (centre.x, centre.y - bodyR * 0.86f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));
    g.setColour (juce::Colour (col::pointer));
    g.strokePath (pointer, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    if (! s.isEnabled())
    {
        g.setColour (juce::Colour (col::background).withAlpha (0.55f));
        g.fillEllipse (centre.x - arcR - 6.0f, centre.y - arcR - 6.0f,
                       (arcR + 6.0f) * 2.0f, (arcR + 6.0f) * 2.0f);
    }
}

void SilvanskyLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float, float,
                                             juce::Slider::SliderStyle style, juce::Slider& s)
{
    const auto b = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float trackW = 3.0f;
    const float alpha = s.isEnabled() ? 1.0f : 0.4f;

    if (style == juce::Slider::LinearHorizontal)
    {
        const float cy = b.getCentreY();

        g.setColour (juce::Colour (col::track));
        g.fillRoundedRectangle (b.getX(), cy - trackW * 0.5f, b.getWidth(), trackW, trackW * 0.5f);

        g.setColour (accentOf (s).withAlpha (alpha));
        g.fillRoundedRectangle (b.getX(), cy - trackW * 0.5f,
                                juce::jmax (1.0f, sliderPos - b.getX()), trackW, trackW * 0.5f);

        const auto thumb = juce::Rectangle<float> (7.0f, juce::jmin (b.getHeight(), 18.0f))
                             .withCentre ({ sliderPos, cy });
        g.setGradientFill (juce::ColourGradient (juce::Colour (col::knobTop),
                                                 thumb.getX(), thumb.getY(),
                                                 juce::Colour (col::knobBot),
                                                 thumb.getRight(), thumb.getBottom(), false));
        g.fillRoundedRectangle (thumb, 2.0f);
        g.setColour (juce::Colour (col::knobEdge));
        g.drawRoundedRectangle (thumb.reduced (0.5f), 2.0f, 1.0f);
        g.setColour (juce::Colour (col::pointer).withAlpha (0.7f));
        g.fillRect (thumb.getCentreX() - 0.5f, thumb.getY() + 4.0f, 1.0f, thumb.getHeight() - 8.0f);
        return;
    }

    if (style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, s);
        return;
    }

    const float cx = b.getCentreX();

    g.setColour (juce::Colour (col::track));
    g.fillRoundedRectangle (cx - trackW * 0.5f, b.getY(), trackW, b.getHeight(), trackW * 0.5f);

    // bipolar ranges read from the centre detent, unipolar ones from the bottom
    const float baseY = s.getMinimum() < -1.0e-4 ? b.getCentreY() : b.getBottom();
    const float top = juce::jmin (baseY, sliderPos);
    const float bot = juce::jmax (baseY, sliderPos);
    g.setColour (accentOf (s).withAlpha (alpha));
    g.fillRoundedRectangle (cx - trackW * 0.5f, top, trackW, juce::jmax (1.0f, bot - top),
                            trackW * 0.5f);

    const auto thumb = juce::Rectangle<float> (juce::jmin (b.getWidth(), 18.0f), 7.0f)
                         .withCentre ({ cx, sliderPos });
    g.setGradientFill (juce::ColourGradient (juce::Colour (col::knobTop),
                                             thumb.getX(), thumb.getY(),
                                             juce::Colour (col::knobBot),
                                             thumb.getRight(), thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 2.0f);
    g.setColour (juce::Colour (col::knobEdge));
    g.drawRoundedRectangle (thumb.reduced (0.5f), 2.0f, 1.0f);
    g.setColour (juce::Colour (col::pointer).withAlpha (0.7f));
    g.fillRect (thumb.getX() + 4.0f, thumb.getCentreY() - 0.5f, thumb.getWidth() - 8.0f, 1.0f);
}

void SilvanskyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                                 const juce::Colour&, bool highlighted, bool down)
{
    const bool on = b.getToggleState();
    const auto r = b.getLocalBounds().toFloat();
    auto base = on ? accentOf (b) : juce::Colour (col::panel);
    if (down) base = base.brighter (0.15f);
    else if (highlighted) base = base.brighter (0.08f);

    g.setColour (base);
    g.fillRoundedRectangle (r, kCorner);

    if (! on)
    {
        g.setColour (juce::Colour (col::panelEdge));
        g.drawRoundedRectangle (r.reduced (0.5f), kCorner, 1.0f);
    }
}

void SilvanskyLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    g.setFont (uiFont (9.0f, on));
    g.setColour ((on ? onAccentFor (accentOf (b)) : juce::Colour (col::mid))
                   .withAlpha (b.isEnabled() ? 1.0f : 0.45f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

void SilvanskyLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    const float alpha = box.isEnabled() ? 1.0f : 0.45f;

    g.setColour (juce::Colour (col::panel).withAlpha (alpha));
    g.fillRoundedRectangle (r, kCorner);
    g.setColour (juce::Colour (col::panelEdge).withAlpha (alpha));
    g.drawRoundedRectangle (r.reduced (0.5f), kCorner, 1.0f);

    juce::Path chevron;
    const float cx = (float) width - 12.0f, cy = (float) height * 0.5f;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
    chevron.lineTo (cx, cy + 2.0f);
    chevron.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (juce::Colour (col::mid).withAlpha (alpha));
    g.strokePath (chevron, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
}

void SilvanskyLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 0, box.getWidth() - 24, box.getHeight());
    label.setFont (getComboBoxFont (box));
}

void SilvanskyLookAndFeel::drawCornerResizer (juce::Graphics& g, int width, int height, bool, bool)
{
    g.setColour (juce::Colour (col::dim).withAlpha (0.5f));
    const float w = (float) width, h = (float) height;
    for (int i = 1; i <= 3; ++i)
    {
        const float inset = (float) i * 4.0f;
        g.drawLine (w - inset, h - 2.0f, w - 2.0f, h - inset, 1.2f);
    }
}

juce::Font SilvanskyLookAndFeel::getLabelFont (juce::Label& l)
{
    return l.getFont();
}

juce::Font SilvanskyLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return uiFont (10.0f);
}

juce::Font SilvanskyLookAndFeel::getPopupMenuFont()
{
    return uiFont (11.0f);
}
