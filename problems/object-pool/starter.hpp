#pragma once
#include <cstddef>
#include <new>
#include <utility>

template <class T, std::size_t Capacity>
class ObjectPool {
    static_assert(Capacity >= 1);

public:
    ObjectPool() {
        // TODO
    }

    ~ObjectPool() {
        // TODO
    }

    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    // Constructs a T from args. Returns nullptr if the pool is exhausted.
    template <class... Args>
    T* acquire(Args&&... args) {
        // TODO
        ((void)args, ...);
        return nullptr;
    }

    // Destroys the object and takes its slot back. Does nothing for nullptr.
    void release(T* object) noexcept {
        // TODO
        (void)object;
    }

    // The number of objects currently acquired.
    std::size_t size() const noexcept {
        // TODO
        return 0;
    }

    static constexpr std::size_t capacity() noexcept { return Capacity; }

private:
    // TODO: storage and free list
};
