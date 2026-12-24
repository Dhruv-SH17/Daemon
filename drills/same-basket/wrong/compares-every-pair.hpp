#pragma once
#include <algorithm>
#include <string>
#include <vector>

inline std::vector<int> group_baskets(const std::vector<std::vector<std::string>>& baskets) {
    std::vector<int> result;
    int next = 0;
    for (std::size_t i = 0; i < baskets.size(); ++i) {
        int group = -1;
        for (std::size_t j = 0; j < i && group < 0; ++j)
            if (std::is_permutation(baskets[i].begin(), baskets[i].end(), baskets[j].begin(), baskets[j].end())) group = result[j];
        result.push_back(group < 0 ? next++ : group);
    }
    return result;
}
