#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::int64_t slowest_rate(const std::vector<std::int64_t>& backlog, std::int64_t ticks) {
    const auto fast_enough = [&](std::int64_t rate) {
        std::int64_t used = 0;
        for (const std::int64_t size : backlog) used += (size + rate - 1) / rate;  // rounded up
        return used <= ticks;
    };
    std::int64_t lo = 1, hi = *std::max_element(backlog.begin(), backlog.end());  // hi always works
    while (lo < hi) {
        const std::int64_t mid = lo + (hi - lo) / 2;
        if (fast_enough(mid)) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}
