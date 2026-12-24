#pragma once
#include <cstddef>
#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <utility>

template <class T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity >= 1);

public:
    RingBuffer() noexcept = default;

    ~RingBuffer() {
        // TODO
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    // Constructs the newest item in place. Returns false if the buffer is full.
    template <class... Args>
    bool try_emplace(Args&&... args) {
        // TODO
        ((void)args, ...);
        return false;
    }

    // Adds the newest item. Returns true if the oldest was dropped to make room.
    bool push_overwrite(T value) {
        // TODO
        (void)value;
        return false;
    }

    // Removes and returns the oldest item.
    std::optional<T> try_pop() {
        // TODO
        return std::nullopt;
    }

    void clear() noexcept {
        // TODO
    }

    // 0 is the oldest item.
    T& operator[](std::size_t i) noexcept {
        // TODO
        (void)i;
        std::terminate();
    }
    const T& operator[](std::size_t i) const noexcept {
        // TODO
        (void)i;
        std::terminate();
    }

    std::size_t size() const noexcept {
        // TODO
        return 0;
    }
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }

private:
    // TODO: storage and position
};
