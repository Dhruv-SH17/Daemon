#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

template <class T, std::size_t Capacity>
class LockFreeStack {
    static_assert(Capacity >= 1 && Capacity < 0xffffffff, "indices must fit in 32 bits");

public:
    LockFreeStack() {
        // TODO
    }
    LockFreeStack(const LockFreeStack&) = delete;
    LockFreeStack& operator=(const LockFreeStack&) = delete;

    // Any thread. Returns false if every node is in use.
    bool try_push(const T& value) {
        // TODO
        (void)value;
        return false;
    }

    // Any thread. Returns false, and leaves out alone, if the stack is empty.
    bool try_pop(T& out) {
        // TODO
        (void)out;
        return false;
    }

private:
    // TODO: a fixed array of nodes, and 64-bit heads that pack an index and a tag
};
