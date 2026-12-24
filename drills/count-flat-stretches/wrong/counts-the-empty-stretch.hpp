#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

inline std::int64_t count_stretches(const std::vector<std::int64_t>& fills, std::int64_t target) {
    std::unordered_map<std::int64_t, std::int64_t> seen;  // prefix sum -> how many times so far
    seen.reserve(fills.size() + 1);
    seen[0] = 1;  // the empty prefix, for stretches that start at the first fill
    std::int64_t sum = 0, count = 0;
    for (const std::int64_t f : fills) {
        sum += f;
        ++seen[sum];  // BUG: with target 0, the prefix matches itself
        if (auto it = seen.find(sum - target); it != seen.end()) count += it->second;
    }
    return count;
}
