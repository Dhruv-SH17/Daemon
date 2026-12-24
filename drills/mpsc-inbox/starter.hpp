#pragma once
#include <algorithm>
#include <atomic>
#include <utility>
#include <vector>

template <class T>
class Inbox {
public:
    Inbox() = default;
    Inbox(const Inbox&) = delete;
    Inbox& operator=(const Inbox&) = delete;

    ~Inbox() {
        // TODO
    }

    // Any thread.
    void post(T value) {
        (void)value;  // TODO
    }

    // Consumer thread only.
    std::vector<T> drain() {
        return {};  // TODO
    }
};
