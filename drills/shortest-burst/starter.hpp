#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// Find and fix the bugs.
inline std::size_t shortest_burst(const std::vector<std::int64_t>& sizes, std::int64_t target) {
    std::size_t left = 0, best = sizes.size();
    int sum = 0;
    for (std::size_t right = 0; right < sizes.size(); ++right) {
        sum += static_cast<int>(sizes[right]);
        if (sum >= target) {
            best = std::min(best, right + 1 - left);
            sum -= static_cast<int>(sizes[left++]);
        }
    }
    return best;
}
