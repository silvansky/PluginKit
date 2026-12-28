#include "Allocation.h"
#include <cstdlib>
#include <new>
#ifdef _WIN32
 #include <malloc.h>
#endif

namespace kit {
thread_local int* counter = nullptr;
static thread_local HeapActivity* activeProbe = nullptr;
#ifdef KIT_DARWIN_HEAP
void watchDarwinHeap(HeapActivity*) noexcept;
#endif

void watchHeap(HeapActivity* next) noexcept
{
    activeProbe = next;
#ifdef KIT_DARWIN_HEAP
    watchDarwinHeap(next);
#endif
}

bool heapProbeWorks()
{
    const auto cpp = measureHeap([] {
        auto* a = ::operator new(8);
        auto* b = ::operator new[](8);
        auto* c = ::operator new(64, std::align_val_t{64});
        auto* d = ::operator new[](64, std::align_val_t{64});
        ::operator delete(a);
        ::operator delete[](b);
        ::operator delete(c, std::align_val_t{64});
        ::operator delete[](d, std::align_val_t{64});
    });
    if (cpp.news != 4 || cpp.deletes != 4) return false;
#ifdef KIT_DARWIN_HEAP
    // Keep the intentional calls even under link-time optimisation.
    auto* volatile allocate = &std::malloc;
    auto* volatile zero = &std::calloc;
    auto* volatile resize = &std::realloc;
    auto* volatile release = &std::free;
    const auto c = measureHeap([&] {
        auto* first = allocate(16);
        auto* second = zero(2, 8);
        auto* larger = resize(first, 32);
        release(larger ? larger : first);
        release(second);
    });
    if (!c.mallocs || !c.callocs || !c.reallocs || c.frees < 2) return false;
#endif
    return true;
}

void track(int* value) { counter = value; }
}

void* operator new(std::size_t n)
{
    if (kit::counter) ++*kit::counter;
    if (kit::activeProbe) ++kit::activeProbe->news;
    if (auto* ptr = std::malloc(n ? n : 1)) return ptr;
    throw std::bad_alloc();
}

void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* ptr) noexcept
{
    if (kit::activeProbe && ptr) ++kit::activeProbe->deletes;
    std::free(ptr);
}
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { ::operator delete(ptr); }

void* operator new(std::size_t n, std::align_val_t align)
{
    if (kit::counter) ++*kit::counter;
    if (kit::activeProbe) ++kit::activeProbe->news;
    const auto a = static_cast<std::size_t>(align);
   #ifdef _WIN32
    if (auto* ptr = _aligned_malloc(n ? n : 1, a)) return ptr;
   #else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, a, n ? n : 1) == 0) return ptr;
   #endif
    throw std::bad_alloc();
}
void* operator new[](std::size_t n, std::align_val_t a) { return ::operator new(n, a); }
void operator delete(void* ptr, std::align_val_t) noexcept
{
    if (kit::activeProbe && ptr) ++kit::activeProbe->deletes;
   #ifdef _WIN32
    _aligned_free(ptr);
   #else
    std::free(ptr);
   #endif
}
void operator delete[](void* ptr, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete(void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete[](void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
