#pragma once

#include "LookAndFeel.h"

namespace sui
{
/** Footer help: a control publishes one line, a child inherits its parent's. */
void setHelp (juce::Component&, const juce::String&);
/** The component the help line came from — itself or the nearest ancestor carrying one. */
const juce::Component* helpSourceOf (const juce::Component&);
juce::String helpOf (const juce::Component&);

/** Segmented switch bound to any ranged parameter (choice or bool). */
class ChoiceSwitch : public juce::Component
{
public:
    ChoiceSwitch (juce::RangedAudioParameter&, juce::StringArray labels, juce::String help);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    int getIndex() const { return index; }
    std::function<void()> onChange;

private:
    juce::StringArray items;
    int index = 0;
    juce::ParameterAttachment attachment;
};

/** Single latching chip bound to a bool parameter. */
class ToggleChip : public juce::Component
{
public:
    ToggleChip (juce::RangedAudioParameter&, juce::String label, juce::String help);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    bool isOn() const { return on; }
    std::function<void()> onChange;

private:
    juce::String text;
    bool on = false;
    juce::ParameterAttachment attachment;
};

/** Slider bound to a parameter, with shift for fine drags and double-click to default. */
class ParamSlider : public juce::Slider
{
public:
    ParamSlider (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
                 juce::String help);
    /** Unattached: the owner drives the value, for state that is not an automatable
        parameter. Give it a range and a default of its own. */
    explicit ParamSlider (juce::String help);

    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void init (const juce::String& help);

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Editable value readout: number in one size, unit in a smaller dim one. */
class ValueField : public juce::Label
{
public:
    ValueField (juce::RangedAudioParameter&, float numberPt, float unitPt, juce::String help);
    /** Unattached: `onEdit` is the only way text gets anywhere, so the owner must set it. */
    ValueField (float numberPt, float unitPt, juce::String help);

    /** Accept a number with the display unit. Unattached fields supply a setter. */
    void setNumericInput (juce::String unit, std::function<void (double)> setter = {});
    void setDisplay (const juce::String& number, const juce::String& unit);
    void setNumberColour (juce::Colour);
    void setMono (bool);
    void setActive (bool);

    /** Replaces the default "parse with the parameter" behaviour. */
    std::function<void (const juce::String&)> onEdit;
    void paint (juce::Graphics&) override;
    void editorShown (juce::TextEditor*) override;

private:
    juce::RangedAudioParameter* param = nullptr;
    juce::String numberText, unitText;
    juce::Colour numberColour { col::text };
    float numPt, uPt;
    bool mono = false;
};
} // namespace sui
