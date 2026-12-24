#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::int64_t best_profit(const std::vector<std::int64_t>& prices, std::int64_t fee) {
    if (prices.empty()) return 0;
    std::int64_t flat = 0;
    for (std::size_t i = 1; i < prices.size(); ++i) flat += std::max<std::int64_t>(0, prices[i] - prices[i - 1] - fee);
    return flat;
}
