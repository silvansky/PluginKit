#pragma once
#include "Processor.h"
#include "ui/Widgets.h"

namespace kit {
// Supply a continuous parameter with a linear 0..1 range.
inline void widgetTests(juce::AudioProcessorValueTreeState& state, const String& id)
{
    auto* param = state.getParameter(id);
    check(param != nullptr, "Missing widget test parameter " + id);
    const auto original = param->getValue();
    const juce::ScopeGuard restoreValue([&] { param->setValueNotifyingHost(original); });
    struct Listener final : juce::AudioProcessorParameter::Listener
    {
        void parameterValueChanged(int, float) override { ++values; }
        void parameterGestureChanged(int, bool starting) override
        {
            if (starting) ++starts;
            else ++ends;
        }
        void clear() { starts = ends = values = 0; }
        bool oneGesture() const { return starts == 1 && ends == 1 && values > 0; }
        int starts = 0, ends = 0, values = 0;
    } listener;
    sui::ParamSlider slider(state, id, "Position");
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setBounds(0, 0, 80, 80);
    sui::ValueField field(*param, 12, 8, "Position");
    field.setNumericInput("%");
    field.setDisplay("50", "%");
    juce::Component child;
    field.addChildComponent(child);
    check(sui::helpSourceOf(child) == &field && sui::helpOf(child) == "Position", "Child help");
    param->setValueNotifyingHost(0.5f);
    param->addListener(&listener);
    const juce::ScopeGuard remove([&] { param->removeListener(&listener); });
    field.setText("bad", juce::sendNotificationSync);
    check(!listener.values && !listener.starts && !listener.ends && field.getText() == "50 %",
          "Invalid input changed the parameter or editor seed");
    field.setText("37,5%", juce::sendNotificationSync);
    check(listener.oneGesture() && std::abs(param->getValue() - 0.375f) < 0.001f, "Percentage gesture");
    listener.clear();
    param->setValueNotifyingHost(0.5f);
    check(listener.values == 1 && !listener.starts && !listener.ends && std::abs(slider.getValue() - 0.5) < 0.001,
          "Host value echoed from slider");

    const auto when = juce::Time::getCurrentTime();
    auto event = [&](float y, bool fine) {
        const auto mods = juce::ModifierKeys::leftButtonModifier | (fine ? juce::ModifierKeys::shiftModifier : 0);
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), {40, y}, mods,
                                0, 0, 0, 0, 0, &slider, &slider, when, {40, 40}, when, 1, y < 40);
    };
    auto drag = [&](bool fine) {
        param->setValueNotifyingHost(0.5f);
        listener.clear();
        slider.mouseDown(event(40, fine));
        slider.mouseDrag(event(30, fine));
        slider.mouseDrag(event(20, fine));
        slider.mouseUp(event(20, fine));
        check(listener.oneGesture(), "Expected one host gesture for a multi-step drag");
        return param->getValue() - 0.5f;
    };
    const float normal = drag(false);
    const float fine = drag(true);
    check(fine > 0 && normal > 3 * fine, "Shift did not reduce drag sensitivity");
    listener.clear();
    slider.mouseDoubleClick(event(40, false));
    check(listener.oneGesture() && std::abs(param->getValue() - param->getDefaultValue()) < 0.001f,
          "Double-click did not reset the parameter");
}
}
