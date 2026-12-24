#pragma once
#include <atomic>

class RefCount {
public:
    // The caller already owns a reference.
    void add() {
        // TODO
    }

    // Returns true if this was the last reference.
    bool release() {
        return false;  // TODO
    }

    int count() const { return count_.load(std::memory_order_relaxed); }

private:
    std::atomic<int> count_{1};
};
