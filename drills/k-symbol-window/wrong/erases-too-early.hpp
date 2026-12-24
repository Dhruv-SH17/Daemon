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
            counts.erase(symbols[left++]);  // BUG: other copies may still be in the window
        }
        best = std::max(best, right + 1 - left);
    }
    return best;
}
