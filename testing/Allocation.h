#pragma once
#include <cstddef>

namespace kit {
struct HeapActivity
{
    int news = 0, deletes = 0;
    int mallocs = 0, callocs = 0, reallocs = 0, frees = 0;

    bool empty() const noexcept
    {
        return !(news || deletes || mallocs || callocs || reallocs || frees);
    }
};

void track(int* count);
void watchHeap(HeapActivity* activity) noexcept;

template<class Fn>
HeapActivity measureHeap(Fn&& fn)
{
    HeapActivity activity;
    watchHeap(&activity);
    struct Stop { ~Stop() { watchHeap(nullptr); } } stop;
    fn();
    return activity;
}

bool heapProbeWorks();
}
