#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::int64_t best_profit(const std::vector<std::int64_t>& prices, std::int64_t fee) {
    std::vector<std::int64_t> best(prices.size() + 1, 0);
    for (std::size_t sell = 0; sell < prices.size(); ++sell) {
        best[sell + 1] = best[sell];
        for (std::size_t buy = 0; buy < sell; ++buy) best[sell + 1] = std::max(best[sell + 1], best[buy] + prices[sell] - prices[buy] - fee);
    }
    return best.back();
}
