#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>

std::vector<int> shrink(std::vector<int> input,
                        const std::function<bool(const std::vector<int>&)>& fails) {
    for (std::size_t block = input.size(); block > 0; block /= 2) {
        for (std::size_t at = 0; at < input.size();) {
            const std::size_t end = std::min(at + block, input.size());
            std::vector<int> smaller(input.begin(), input.begin() + at);
            smaller.insert(smaller.end(), input.begin() + end, input.end());
            if (fails(smaller)) input = smaller; else at = end;
        }
    }
    return input;
}
