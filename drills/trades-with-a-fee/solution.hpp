#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::int64_t best_profit(const std::vector<std::int64_t>& prices, std::int64_t fee) {
    if (prices.empty()) return 0;
    std::int64_t flat = 0, holding = -prices[0];  // the most cash possible in each state
    for (const std::int64_t p : prices) {
        const std::int64_t sold = holding + p - fee;
        holding = std::max(holding, flat - p);
        flat = std::max(flat, sold);
    }
    return flat;
}
