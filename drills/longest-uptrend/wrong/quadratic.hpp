#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::size_t longest_uptrend(const std::vector<std::int64_t>& prices) {
    std::vector<std::size_t> len(prices.size(), 1);
    std::size_t best = 0;
    for (std::size_t i = 0; i < prices.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j)
            if (prices[j] < prices[i]) len[i] = std::max(len[i], len[j] + 1);
        best = std::max(best, len[i]);
    }
    return best;
}
