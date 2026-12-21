#include "AllocationDetector.h"

#include <cstdlib>
#include <new>

namespace
{
thread_local bool active = false;
thread_local int allocations = 0;

void note() noexcept
{
    if (active)
        ++allocations;
}
}

AllocationDetector::AllocationDetector()
{
    allocations = 0;
    active = true;
}

AllocationDetector::~AllocationDetector() { active = false; }
int AllocationDetector::count() const { return allocations; }

#if defined(__GLIBC__)

// On Linux the C functions are wrapped, which also covers operator new and juce::HeapBlock.
extern "C"
{
void* __libc_malloc (size_t);
void* __libc_calloc (size_t, size_t);
void* __libc_realloc (void*, size_t);
void __libc_free (void*);

void* malloc (size_t size) { note(); return __libc_malloc (size); }
void* calloc (size_t n, size_t size) { note(); return __libc_calloc (n, size); }
void* realloc (void* p, size_t size) { note(); return __libc_realloc (p, size); }
void free (void* p) { if (p != nullptr) note(); __libc_free (p); }
}

#else

void* operator new (std::size_t size)
{
    note();

    if (auto* p = std::malloc (size == 0 ? 1 : size))
        return p;

    throw std::bad_alloc();
}

void operator delete (void* p) noexcept { if (p != nullptr) note(); std::free (p); }
void operator delete (void* p, std::size_t) noexcept { if (p != nullptr) note(); std::free (p); }

#endif
