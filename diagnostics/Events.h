#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace kit {
// One producer (processBlock) and one consumer (message thread) per instance.
template<unsigned Capacity = 128>
class Events
{
public:
    struct Event { unsigned id; float value; };
    static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0);
    static_assert(std::atomic<unsigned>::is_always_lock_free);

    bool push(unsigned id, float value) noexcept
    {
        const auto w = write.load(std::memory_order_relaxed);
        if (w - read.load(std::memory_order_acquire) == Capacity)
        {
            lost.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        ring[w % Capacity] = {id, value};
        write.store(w + 1, std::memory_order_release);
        return true;
    }

    bool parameter(unsigned id, float value, std::uint64_t sample, unsigned interval) noexcept
    {
        if (id >= next.size() || sample < next[id]) return false;
        next[id] = sample + interval;
        return push(id, value);
    }

    template<class Sink>
    unsigned drain(Sink sink)
    {
        auto r = read.load(std::memory_order_relaxed);
        const auto w = write.load(std::memory_order_acquire);
        while (r != w) sink(ring[r++ % Capacity]);
        read.store(r, std::memory_order_release);
        return lost.exchange(0, std::memory_order_relaxed);
    }

private:
    std::array<Event, Capacity> ring {};
    std::array<std::uint64_t, 256> next {};
    std::atomic<unsigned> write {}, read {}, lost {};
};
}
