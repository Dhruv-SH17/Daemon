#pragma once
#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <vector>

inline std::size_t longest_stretch(const std::vector<int>& symbols, std::size_t k) {
    std::unordered_map<int, std::size_t> counts;  // symbols in the window [left, right]
    std::size_t left = 0, best = 0;
    for (std::size_t right = 0; right < symbols.size(); ++right) {
        ++counts[symbols[right]];
        while (counts.size() > k) {
            const auto it = counts.find(symbols[left++]);
            if (it->second > 0) --it->second;
            if (left > right) break;
        }
        best = std::max(best, right + 1 - left);
    }
    return best;
}
