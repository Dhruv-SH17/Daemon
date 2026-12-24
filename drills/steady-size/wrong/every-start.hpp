#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::int64_t best_steady(const std::vector<std::int64_t>& depth) {
    std::int64_t best = 0;
    for (std::size_t i = 0; i < depth.size(); ++i) {
        std::int64_t low = depth[i];
        for (std::size_t j = i; j < depth.size(); ++j) {
            low = std::min(low, depth[j]);
            best = std::max(best, low * static_cast<std::int64_t>(j + 1 - i));
        }
    }
    return best;
}
