#pragma once
#include <atomic>
#include <cstddef>

template <class T, std::size_t Capacity>
class MpmcQueue {
    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    MpmcQueue() {
        // TODO
    }
    MpmcQueue(const MpmcQueue&) = delete;
    MpmcQueue& operator=(const MpmcQueue&) = delete;

    // Any thread. Returns false if the queue is full.
    bool try_push(const T& value) {
        // TODO
        (void)value;
        return false;
    }

    // Any thread. Returns false, and leaves out alone, if the queue is empty.
    bool try_pop(T& out) {
        // TODO
        (void)out;
        return false;
    }

private:
    // TODO: slots with sequence numbers, and two positions
};
