#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::size_t longest_uptrend(const std::vector<std::int64_t>& prices) {
    std::size_t best = 0, run = 0;
    for (std::size_t i = 0; i < prices.size(); ++i) {
        run = i > 0 && prices[i - 1] < prices[i] ? run + 1 : 1;
        best = std::max(best, run);
    }
    return best;
}
