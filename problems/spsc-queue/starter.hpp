#pragma once
#include <atomic>
#include <cstddef>

template <class T, std::size_t Capacity>
class SpscQueue {
    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    // Producer thread only. Returns false if the queue is full.
    bool try_push(const T& value) {
        // TODO
        (void)value;
        return false;
    }

    // Consumer thread only. Returns false if the queue is empty.
    bool try_pop(T& out) {
        // TODO
        (void)out;
        return false;
    }

    std::size_t size() const {
        // TODO
        return 0;
    }

private:
    // TODO: storage and indices
};
