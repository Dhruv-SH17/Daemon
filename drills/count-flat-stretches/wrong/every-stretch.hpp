#pragma once
#include <cstdint>
#include <vector>

inline std::int64_t count_stretches(const std::vector<std::int64_t>& fills, std::int64_t target) {
    std::int64_t count = 0;
    for (std::size_t i = 0; i < fills.size(); ++i) {
        std::int64_t sum = 0;
        for (std::size_t j = i; j < fills.size(); ++j) count += (sum += fills[j]) == target;
    }
    return count;
}
