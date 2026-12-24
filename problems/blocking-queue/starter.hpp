#pragma once
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class BlockingQueue {
public:
    explicit BlockingQueue(std::size_t capacity) {
        // TODO
        (void)capacity;
    }
    BlockingQueue(const BlockingQueue&) = delete;
    BlockingQueue& operator=(const BlockingQueue&) = delete;

    // Waits while the queue is full and open. Returns false if the queue is closed.
    bool push(T value) {
        // TODO
        (void)value;
        return false;
    }

    // Waits while the queue is empty and open. Returns nullopt once it is closed and empty.
    std::optional<T> pop() {
        // TODO
        return std::nullopt;
    }

    // Stops new items, and wakes every waiting thread. Remaining items can still be popped.
    void close() {
        // TODO
    }

    std::size_t size() const {
        // TODO
        return 0;
    }

private:
    // TODO: storage and synchronisation
};
