#pragma once
#include <cstddef>
#include <new>
#include <type_traits>

class Arena {
public:
    explicit Arena(std::size_t bytes) {
        // TODO
        (void)bytes;
    }

    ~Arena() {
        // TODO
    }

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    // align is a power of two. Throws std::bad_alloc if the request doesn't fit.
    void* allocate(std::size_t bytes, std::size_t align) {
        // TODO
        (void)bytes;
        (void)align;
        throw std::bad_alloc{};
    }

    void reset() noexcept {
        // TODO
    }

    std::size_t used() const noexcept { return 0; }      // TODO
    std::size_t capacity() const noexcept { return 0; }  // TODO

private:
    // TODO
};

template <class T>
class ArenaAllocator {
public:
    using value_type = T;
    // TODO: propagation traits

    explicit ArenaAllocator(Arena& arena) noexcept {
        // TODO
        (void)arena;
    }

    // Containers use this to turn an allocator for T into one for their node type.
    template <class U>
    ArenaAllocator(const ArenaAllocator<U>& other) noexcept {
        // TODO
        (void)other;
    }

    T* allocate(std::size_t n) {
        // TODO
        (void)n;
        throw std::bad_alloc{};
    }

    void deallocate(T* p, std::size_t n) noexcept {
        (void)p;
        (void)n;
    }

    Arena* arena() const noexcept { return nullptr; }  // TODO
};

template <class T, class U>
bool operator==(const ArenaAllocator<T>& a, const ArenaAllocator<U>& b) noexcept {
    // TODO
    (void)a;
    (void)b;
    return false;
}
