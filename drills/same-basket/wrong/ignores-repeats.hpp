#pragma once
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

inline std::vector<int> group_baskets(const std::vector<std::vector<std::string>>& baskets) {
    std::unordered_map<std::string, int> groups;
    std::vector<int> result;
    result.reserve(baskets.size());
    for (auto basket : baskets) {  // a copy, so that it can be sorted
        std::sort(basket.begin(), basket.end());
        basket.erase(std::unique(basket.begin(), basket.end()), basket.end());
        std::string key;
        for (const auto& symbol : basket) {
            key += symbol;
            key += ',';  // keeps {AB, C} apart from {A, BC}
        }
        const int next = static_cast<int>(groups.size());
        result.push_back(groups.try_emplace(std::move(key), next).first->second);
    }
    return result;
}
