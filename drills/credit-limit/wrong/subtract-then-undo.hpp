#pragma once
#include <atomic>
#include <cstdint>

class CreditLimit {
public:
    explicit CreditLimit(std::int64_t limit) : available_(limit) {}

    // All or nothing.
    bool try_reserve(std::int64_t amount) {
        if (available_.fetch_sub(amount, std::memory_order_relaxed) >= amount) return true;
        available_.fetch_add(amount, std::memory_order_relaxed);
        return false;
    }

    // Gives back what was reserved. Can't fail, so it needs no loop.
    void release(std::int64_t amount) { available_.fetch_add(amount, std::memory_order_relaxed); }

    std::int64_t available() const { return available_.load(std::memory_order_relaxed); }

private:
    std::atomic<std::int64_t> available_;
};
