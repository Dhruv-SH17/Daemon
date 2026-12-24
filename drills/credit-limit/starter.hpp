#pragma once
#include <atomic>
#include <cstdint>

class CreditLimit {
public:
    explicit CreditLimit(std::int64_t limit) : available_(limit) {}

    // All or nothing.
    bool try_reserve(std::int64_t amount) {
        (void)amount;  // TODO
        return false;
    }

    // Gives back what was reserved.
    void release(std::int64_t amount) {
        (void)amount;  // TODO
    }

    std::int64_t available() const { return available_.load(std::memory_order_relaxed); }

private:
    std::atomic<std::int64_t> available_;
};
