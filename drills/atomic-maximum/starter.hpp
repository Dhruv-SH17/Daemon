#pragma once
#include <atomic>
#include <cstdint>

inline std::int64_t fetch_max(std::atomic<std::int64_t>& target, std::int64_t value) {
    (void)value;  // TODO
    return target.load(std::memory_order_relaxed);
}
