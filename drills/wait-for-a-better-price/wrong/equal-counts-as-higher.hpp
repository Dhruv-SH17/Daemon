#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::vector<std::size_t> ticks_until_higher(const std::vector<std::int64_t>& prices) {
    std::vector<std::size_t> wait(prices.size(), 0);
    std::vector<std::size_t> waiting;  // indices with no answer yet; their prices never increase
    for (std::size_t i = 0; i < prices.size(); ++i) {
        while (!waiting.empty() && prices[waiting.back()] <= prices[i]) {
            wait[waiting.back()] = i - waiting.back();
            waiting.pop_back();
        }
        waiting.push_back(i);
    }
    return wait;
}
