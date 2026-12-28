#include "diagnostics/Events.h"
#include "testing/Allocation.h"
#include "testing/ParameterContract.h"
#include "testing/Signals.h"
#include "ui/NumericInput.h"
#include <new>
#include <iostream>

int main()
{
    if (!kit::heapProbeWorks()) return 11;
    using sui::parseDisplayValue;
    if (parseDisplayValue(" 125 % ", "%") != 1.25 || parseDisplayValue("50", "%") != 0.5 ||
        parseDisplayValue("250ms", "s") != 0.25 || parseDisplayValue("1,5 s", "s") != 1.5 ||
        parseDisplayValue("2X", "x") != 2 || parseDisplayValue("+3.5 db", "dB") != 3.5 ||
        parseDisplayValue("-6dB", "dB") != -6 || parseDisplayValue("1.25", "") != 1.25) return 12;
    for (auto bad : {"", " ", "nan", "Inf", "-Infinity", "1e1000", "7 dB", "2..1", "2 % %", "3 4", "1%oops"})
        if (parseDisplayValue(bad, "%")) return 13;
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
    const std::string pan = "pan v1 -1 1 step 0.01 default 0.50000";
    const auto row = pan + " -0.500 -0.000 0.500";
    const std::array probes {-0.5f, 0.0f, 0.5f};
    if (!kit::matchesParameter(row, pan, probes, false, "")) return 8;
    if (kit::matchesParameter(row, pan, {-0.5f, 0.001f, 0.5f}, false, "") ||
        kit::matchesParameter(row, "pan v1 -1 1 step 0.01 default 0.50001", probes, false, "") ||
        kit::matchesParameter(row + " extra", pan, probes, false, "") ||
        kit::matchesParameter(row + " 1 bar=0.50000", pan, probes, false, " 1 bar=0.50001")) return 9;
    const std::string timeRow = "time 196.962 1984.341 7666.039";
    if (!kit::matchesParameter(timeRow, "time", {196.962f, 1984.341f, 7666.040f}, true, "") ||
        kit::matchesParameter(timeRow, "time", {196.962f, 1984.341f, 7666.050f}, true, "") ||
        kit::matchesParameter(timeRow, "time", {196.962f, 1984.341f, 7666.040f}, false, "")) return 10;
    std::cout << "Signal, queue, throttle, allocation and parameter probes passed\n";
}
