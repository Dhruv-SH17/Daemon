#pragma once
#include <atomic>
#include <cstdint>

inline std::int64_t fetch_max(std::atomic<std::int64_t>& target, std::int64_t value) {
    std::int64_t seen = target.load(std::memory_order_relaxed);
    if (seen < value) target.store(value, std::memory_order_relaxed);
    return seen;
}
