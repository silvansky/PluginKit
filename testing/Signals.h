#pragma once
#include <cmath>
#include <cstdint>

namespace kit {
enum class Signal { silence, impulse, constant, sine, noise };

struct Generator
{
    std::uint32_t seed = 1234567;
    int sample = 0;
    float next(Signal type, double rate)
    {
        const int n = sample++;
        switch (type)
        {
            case Signal::silence: return 0;
            case Signal::impulse: return n == 0 ? 0.75f : 0.0f;
            case Signal::constant: return 0.25f;
            case Signal::sine: return static_cast<float>(0.5 * std::sin(6283.185307179586 * n / rate));
            case Signal::noise:
                seed = seed * 1664525u + 1013904223u;
                return static_cast<float>(seed >> 8) / 16777216.0f - 0.5f;
        }
        return 0;
    }
};
}
