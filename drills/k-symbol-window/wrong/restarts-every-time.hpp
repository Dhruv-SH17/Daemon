#pragma once
#include <algorithm>
#include <cstddef>
#include <unordered_set>
#include <vector>

inline std::size_t longest_stretch(const std::vector<int>& symbols, std::size_t k) {
    std::size_t best = 0;
    for (std::size_t i = 0; i < symbols.size(); ++i) {
        std::unordered_set<int> seen;
        std::size_t j = i;
        for (; j < symbols.size(); ++j) {
            seen.insert(symbols[j]);
            if (seen.size() > k) break;
        }
        best = std::max(best, j - i);
    }
    return best;
}
