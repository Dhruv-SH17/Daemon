#pragma once
#include <atomic>
#include <cstdint>

inline std::int64_t fetch_max(std::atomic<std::int64_t>& target, std::int64_t value) {
    std::int64_t seen = target.load(std::memory_order_relaxed);
    // A failed exchange refreshes `seen`, so the comparison always uses the latest value.
    if (seen < value) while (!target.compare_exchange_weak(seen, value, std::memory_order_relaxed)) {
    }
    return seen;
}
