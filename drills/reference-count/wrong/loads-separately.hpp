#pragma once
#include <atomic>

class RefCount {
public:
    // The caller already owns a reference, so the count can't reach zero meanwhile, and nothing is published.
    void add() { count_.fetch_add(1, std::memory_order_relaxed); }

    // Returns true if this was the last reference.
    bool release() {
        // Release: my writes to the object come before this. Acquire: the last owner sees everyone's.
        count_.fetch_sub(1, std::memory_order_acq_rel);
        return count_.load(std::memory_order_acquire) == 0;
    }

    int count() const { return count_.load(std::memory_order_relaxed); }

private:
    std::atomic<int> count_{1};
};
