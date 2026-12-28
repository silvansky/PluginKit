#include <cstdlib>
#include <new>
#ifdef _WIN32
 #include <malloc.h>
#endif

namespace kit {
thread_local int* counter = nullptr;
void track(int* value);
void track(int* value) { counter = value; }
}

void* operator new(std::size_t n)
{
    if (kit::counter) ++*kit::counter;
    if (auto* ptr = std::malloc(n ? n : 1)) return ptr;
    throw std::bad_alloc();
}

void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* ptr) noexcept { std::free(ptr); }
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { ::operator delete(ptr); }

void* operator new(std::size_t n, std::align_val_t align)
{
    if (kit::counter) ++*kit::counter;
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
   #ifdef _WIN32
    _aligned_free(ptr);
   #else
    std::free(ptr);
   #endif
}
void operator delete[](void* ptr, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete(void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete[](void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
