#include "diagnostics/Events.h"
#include "testing/Signals.h"
#include <new>
#include <iostream>

namespace kit { void track(int*); }

int main()
{
    kit::Generator a, b;
    float power = 0;
    for (int i = 0; i < 4096; ++i)
    {
        float v = a.next(kit::Signal::noise, 48000);
        if (v != b.next(kit::Signal::noise, 48000)) return 1;
        power += v * v;
    }
    if (power < 300 || power > 400) return 2;

    kit::Events<4> events;
    int allocations = 0;
    kit::track(&allocations);
    for (unsigned i = 0; i < 6; ++i)
        if (events.push(i, 1) != (i < 4)) return 3;
    kit::track(nullptr);
    if (allocations) return 4;
    unsigned order = 0;
    if (events.drain([&](auto e) { order = order * 10 + e.id; }) != 2 || order != 123) return 5;
    if (!events.parameter(1, 0, 0, 32) || events.parameter(1, 1, 31, 32) ||
        !events.parameter(1, 1, 32, 32)) return 6;
    kit::track(&allocations);
    auto* test = ::operator new[](4);
    kit::track(nullptr);
    ::operator delete[](test);
    if (allocations != 1) return 7;
    std::cout << "Signal, queue, throttle and allocation probes passed\n";
}
