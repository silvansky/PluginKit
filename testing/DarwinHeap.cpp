// Linked only to test executables. dyld redirects calls made by other images,
// leaving calls from this library bound to the original allocator.
#include "Allocation.h"
#include <cstdlib>

namespace kit {
static thread_local HeapActivity* recording = nullptr;
void watchDarwinHeap(HeapActivity*) noexcept;
void watchDarwinHeap(HeapActivity* next) noexcept { recording = next; }

static void* countedMalloc(std::size_t n)
{
    if (recording) ++recording->mallocs;
    return std::malloc(n);
}

static void* countedCalloc(std::size_t n, std::size_t size)
{
    if (recording) ++recording->callocs;
    return std::calloc(n, size);
}

static void* countedRealloc(void* ptr, std::size_t size)
{
    if (recording) ++recording->reallocs;
    return std::realloc(ptr, size);
}

static void countedFree(void* ptr)
{
    if (recording && ptr) ++recording->frees;
    std::free(ptr);
}

#define KIT_INTERPOSE(hook, original) \
    __attribute__((used, section("__DATA,__interpose"))) \
    static const struct { decltype(&hook) replacement; decltype(&original) target; } \
        hook##Pair = { &hook, &original }
KIT_INTERPOSE(countedMalloc, std::malloc);
KIT_INTERPOSE(countedCalloc, std::calloc);
KIT_INTERPOSE(countedRealloc, std::realloc);
KIT_INTERPOSE(countedFree, std::free);
#undef KIT_INTERPOSE
}
