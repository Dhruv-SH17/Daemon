#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>

class Arena {
public:
    // new std::byte[n] is aligned to 16 on x86-64 Linux, and leaves the block uninitialised.
    explicit Arena(std::size_t bytes) : block_(new std::byte[bytes]), capacity_(bytes) {}

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    void* allocate(std::size_t bytes, std::size_t align) {
        std::byte* const next = block_.get() + used_;
        // Align the address, not the offset: the block itself may only be aligned to 16.
        const std::size_t padding = (0 - reinterpret_cast<std::uintptr_t>(next)) & (align - 1);
        const std::size_t left = capacity_ - used_;
        (void)left;
        if (used_ + padding + bytes > capacity_) throw std::bad_alloc{};  // can't overflow for a huge size
        used_ += padding + bytes;
        return next + padding;
    }

    void reset() noexcept { used_ = 0; }
    std::size_t used() const noexcept { return used_; }
    std::size_t capacity() const noexcept { return capacity_; }

private:
    std::unique_ptr<std::byte[]> block_;
    std::size_t capacity_;
    std::size_t used_ = 0;
};

template <class T>
class ArenaAllocator {
public:
    using value_type = T;
    // Taking the source's allocator lets move assignment and swap just exchange pointers.
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;
    // A container that is copied into stays in its own arena.
    using propagate_on_container_copy_assignment = std::false_type;
    using is_always_equal = std::false_type;

    explicit ArenaAllocator(Arena& arena) noexcept : arena_(&arena) {}

    template <class U>
    ArenaAllocator(const ArenaAllocator<U>& other) noexcept : arena_(other.arena()) {}

    T* allocate(std::size_t n) {
        if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) throw std::bad_array_new_length{};
        return static_cast<T*>(arena_->allocate(n * sizeof(T), alignof(T)));
    }

    void deallocate(T*, std::size_t) noexcept {}

    Arena* arena() const noexcept { return arena_; }

private:
    Arena* arena_;  // a pointer, so that the allocator can be assigned
};

template <class T, class U>
bool operator==(const ArenaAllocator<T>& a, const ArenaAllocator<U>& b) noexcept {
    return a.arena() == b.arena();
}
