#include "Widgets.h"
#include "NumericInput.h"

namespace sui
{
namespace
{
const juce::Identifier kHelpId { "help" };
}

void setHelp (juce::Component& c, const juce::String& text)
{
    c.getProperties().set (kHelpId, text);
}

const juce::Component* helpSourceOf (const juce::Component& c)
{
    for (const auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (p->getProperties().contains (kHelpId))
            return p;

    return nullptr;
}

juce::String helpOf (const juce::Component& c)
{
    if (const auto* source = helpSourceOf (c))
        return source->getProperties()[kHelpId].toString();

    return {};
}

//==============================================================================
ChoiceSwitch::ChoiceSwitch (juce::RangedAudioParameter& p, juce::StringArray labels,
                            juce::String help)
    : items (std::move (labels)),
      attachment (p, [this] (float v)
      {
          index = (int) std::round (v);
          repaint();
          if (onChange) onChange();
      })
{
    setHelp (*this, help);
    attachment.sendInitialUpdate();
}

void ChoiceSwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const int n = juce::jmax (1, items.size());
    const float segW = (b.getWidth() - kSwitchGap * (float) (n - 1)) / (float) n;
    const auto accent = accentOf (*this);

    for (int i = 0; i < items.size(); ++i)
        drawSwitchSegment (g, { b.getX() + (float) i * (segW + kSwitchGap), b.getY(),
                                segW, b.getHeight() },
                           items[i], i == index, isEnabled(), accent);
}

void ChoiceSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (items.isEmpty() || getWidth() <= 0 || ! isEnabled()) return;
    const int seg = juce::jlimit (0, items.size() - 1, e.x * items.size() / getWidth());
    attachment.setValueAsCompleteGesture ((float) seg);
}

//==============================================================================
ToggleChip::ToggleChip (juce::RangedAudioParameter& p, juce::String label, juce::String help)
    : text (std::move (label)),
      attachment (p, [this] (float v)
      {
          on = v > 0.5f;
          repaint();
          if (onChange) onChange();
      })
{
    setHelp (*this, help);
    attachment.sendInitialUpdate();
}

void ToggleChip::paint (juce::Graphics& g)
{
    drawSwitchSegment (g, getLocalBounds().toFloat(), text, on, isEnabled(), accentOf (*this));
}

void ToggleChip::mouseDown (const juce::MouseEvent&)
{
    if (isEnabled())
        attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);
}

//==============================================================================
void ParamSlider::init (const juce::String& help)
{
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (kRotaryStart, kRotaryEnd, true);
    setHelp (*this, help);
}

ParamSlider::ParamSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                          juce::String help)
{
    init (help);

    if (auto* p = state.getParameter (paramId))
        setDoubleClickReturnValue (true, p->getNormalisableRange()
                                            .convertFrom0to1 (p->getDefaultValue()));

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        state, paramId, *this);
}

ParamSlider::ParamSlider (juce::String help)
{
    init (help);
}

void ParamSlider::mouseDown (const juce::MouseEvent& e)
{
    // rotaries take a longer drag; the linear ones have no sensitivity of their own, so
    // fine mode there means switching to velocity tracking for the duration of the drag
    const bool fine = e.mods.isShiftDown();

    if (getSliderStyle() == juce::Slider::RotaryHorizontalVerticalDrag)
    {
        setMouseDragSensitivity (fine ? 1400 : 250);
    }
    else
    {
        setVelocityBasedMode (fine);
        if (fine) setVelocityModeParameters (0.2, 1, 0.0, false);
    }

    juce::Slider::mouseDown (e);
}

void ParamSlider::mouseUp (const juce::MouseEvent& e)
{
    juce::Slider::mouseUp (e);
    setVelocityBasedMode (false);
}

//==============================================================================
ValueField::ValueField (float numberPt, float unitPt, juce::String help)
    : numPt (numberPt), uPt (unitPt)
{
    setJustificationType (juce::Justification::centred);
    setEditable (true, true, false);
    setHelp (*this, help);

    onTextChange = [this] { if (onEdit) onEdit (getText()); };
}

ValueField::ValueField (juce::RangedAudioParameter& p, float numberPt, float unitPt,
                        juce::String help)
    : ValueField (numberPt, unitPt, std::move (help))
{
    param = &p;

    onEdit = [this] (const juce::String& t)
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getValueForText (t));
        param->endChangeGesture();
    };
}

void ValueField::setNumericInput (juce::String unit, std::function<void (double)> setter)
{
    jassert (param != nullptr || setter);
    onEdit = [this, suffix = unit.toStdString(), apply = std::move (setter)] (const juce::String& text)
    {
        const auto value = parseDisplayValue (text.toStdString(), suffix);
        // Keep the editor seed in sync even if a rejected or rounded edit leaves
        // the cached display value unchanged on the next timer tick.
        setText (unitText.isEmpty() ? numberText : numberText + " " + unitText, juce::dontSendNotification);
        if (! value || ! isEnabled()) return;
        if (apply)
        {
            apply (*value);
            return;
        }
        if (param == nullptr) return;
        const auto& range = param->getNormalisableRange();
        const auto plain = std::clamp (*value, (double) range.start, (double) range.end);
        const auto normalised = param->convertTo0to1 ((float) plain);
        if (juce::approximatelyEqual (param->getValue(), normalised)) return;
        param->beginChangeGesture();
        param->setValueNotifyingHost (normalised);
        param->endChangeGesture();
    };
}

void ValueField::setNumberColour (juce::Colour c)
{
    if (numberColour == c) return;
    numberColour = c;
    repaint();
}

void ValueField::setMono (bool shouldBeMono)
{
    if (mono == shouldBeMono) return;
    mono = shouldBeMono;
    repaint();
}

void ValueField::setDisplay (const juce::String& number, const juce::String& unit)
{
    if (isBeingEdited() || (numberText == number && unitText == unit)) return;

    numberText = number;
    unitText = unit;
    // the label's own text seeds the editor, so it carries the unit
    setText (unit.isEmpty() ? number : number + " " + unit, juce::dontSendNotification);
    repaint();
}

void ValueField::setActive (bool active)
{
    setEnabled (active);
    setEditable (active, active, false);
    repaint();
}

void ValueField::editorShown (juce::TextEditor* ed)
{
    // the default label editor font is 15 px, which overflows the shorter fields
    auto f = mono ? monoFont (numPt) : uiFont (numPt);
    const float maxH = (float) getHeight() - 2.0f;
    if (f.getHeight() > maxH) f = f.withHeight (maxH);

    ed->setBorder ({ 1, 1, 1, 1 });
    ed->setIndents (2, juce::roundToInt (((float) getHeight() - 2.0f - f.getHeight()) * 0.5f));
    ed->setJustification (juce::Justification::centred);
    ed->applyFontToAllText (f);
}

void ValueField::paint (juce::Graphics& g)
{
    if (isBeingEdited()) return;   // the text editor carries its own boxed treatment

    const auto nf = mono ? monoFont (numPt) : uiFont (numPt);
    const auto uf = mono ? monoFont (uPt) : uiFont (uPt);
    const auto unit = unitText.isEmpty() ? juce::String() : " " + unitText;
    const float nw = juce::GlyphArrangement::getStringWidth (nf, numberText);
    const float uw = unit.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (uf, unit);
    const float x = ((float) getWidth() - nw - uw) * 0.5f;
    const float baseline = ((float) getHeight() - nf.getHeight()) * 0.5f + nf.getAscent();
    const float alpha = isEnabled() ? 1.0f : 0.5f;

    g.setFont (nf);
    g.setColour (numberColour.withMultipliedAlpha (alpha));
    g.drawSingleLineText (numberText, juce::roundToInt (x), juce::roundToInt (baseline));

    if (uw > 0.0f)
    {
        g.setFont (uf);
        g.setColour (juce::Colour (col::dim).withMultipliedAlpha (alpha));
        g.drawSingleLineText (unit, juce::roundToInt (x + nw), juce::roundToInt (baseline));
    }
}
} // namespace sui
