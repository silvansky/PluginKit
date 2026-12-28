#pragma once
#include <juce_events/juce_events.h>
#if JUCE_DEBUG && !defined(KIT_DISABLE_TRACE)
 #include "Events.h"

namespace kit {
class Trace final : private juce::Timer
{
public:
    explicit Trace(const char* label) : name(label) { startTimerHz(5); }
    ~Trace() override { stopTimer(); }

    void block(int size, float value) noexcept
    {
        if (size != previousSize)
        {
            events.push(1, static_cast<float>(size));
            previousSize = size;
        }
        if (!juce::approximatelyEqual(value, previousValue) && events.parameter(0, value, sample, 4800))
            previousValue = value;
        sample += static_cast<unsigned>(size);
    }

private:
    void timerCallback() override
    {
        const auto dropped = events.drain([this](auto event) {
            juce::Logger::writeToLog(juce::String(name) + (event.id ? " block " : " value ") + juce::String(event.value));
        });
        if (dropped) juce::Logger::writeToLog(juce::String(name) + " events dropped " + juce::String(dropped));
    }

    Events<> events;
    const char* name;
    int previousSize = 0;
    float previousValue = 0;
    std::uint64_t sample = 0;
};
}
 #define KIT_TRACE_MEMBER(name) kit::Trace kitTrace {name};
 #define KIT_TRACE_BLOCK(size, value) kitTrace.block(size, value)
#else
 #define KIT_TRACE_MEMBER(name)
 #define KIT_TRACE_BLOCK(size, value) ((void) 0)
#endif
