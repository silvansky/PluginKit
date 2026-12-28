#include "diagnostics/Trace.h"
#include "testing/Allocation.h"
#include <iostream>
#include <thread>
#include <type_traits>

struct ProcessorProbe
{
    KIT_TRACE_MEMBER("Probe")
    void process(int samples, float value)
    {
        KIT_TRACE_BLOCK(samples, value);
    }
};

struct Log final : juce::Logger
{
    void logMessage(const juce::String& line) override
    {
        if (!line.startsWith("Probe ")) return;
        if (!juce::MessageManager::getInstance()->isThisTheMessageThread()) wrongThread = true;
        if (line.startsWith("Probe block ")) ++blocks;
        if (line.startsWith("Probe value ")) ++values;
        if (line.startsWith("Probe events dropped ")) dropped += line.getTrailingIntValue();
    }

    bool wrongThread = false;
    int blocks = 0, values = 0, dropped = 0;
};

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    Log log;
    auto* previous = juce::Logger::getCurrentLogger();
    juce::Logger::setCurrentLogger(&log);
    const juce::ScopeGuard restore([&] { juce::Logger::setCurrentLogger(previous); });
    ProcessorProbe probe;
    kit::HeapActivity heap;
    std::thread producer([&] {
        heap = kit::measureHeap([&] {
            for (int i = 0; i < 400; ++i)
                probe.process(1 + i % 2, i % 2 ? 0.25f : 0.75f);
        });
    });
    producer.join();
    if (!heap.empty() || log.blocks || log.values || log.dropped || log.wrongThread) return 1;
    for (int i = 0; i < 100 && !log.blocks; ++i)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
       #if !JUCE_DEBUG || defined(KIT_DISABLE_TRACE)
        if (i >= 25) break;
       #endif
    }
    std::cout << "blocks=" << log.blocks << " values=" << log.values << " dropped=" << log.dropped << '\n';
   #if JUCE_DEBUG && !defined(KIT_DISABLE_TRACE)
    // 400 block changes and one unthrottled value fill a 128-event queue.
    return log.wrongThread || log.blocks != 127 || log.values != 1 || log.dropped != 273;
   #else
    static_assert(std::is_empty_v<ProcessorProbe>);
    return log.wrongThread || log.blocks || log.values || log.dropped;
   #endif
}
