#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::vector<std::size_t> ticks_until_higher(const std::vector<std::int64_t>& prices) {
    std::vector<std::size_t> wait(prices.size(), 0);
    for (std::size_t i = 0; i < prices.size(); ++i)
        for (std::size_t j = i + 1; j < prices.size(); ++j)
            if (prices[j] > prices[i]) {
                wait[i] = j - i;
                break;
            }
    return wait;
}
