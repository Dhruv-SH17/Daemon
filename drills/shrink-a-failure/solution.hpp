#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

std::vector<int> shrink(std::vector<int> input,
                        const std::function<bool(const std::vector<int>&)>& fails) {
    std::size_t block = std::max<std::size_t>(input.size() / 2, 1);
    while (!input.empty()) {
        bool removed = false;
        for (std::size_t at = 0; at < input.size();) {
            const std::size_t end = std::min(at + block, input.size());
            std::vector<int> smaller(input.begin(), input.begin() + at);
            smaller.insert(smaller.end(), input.begin() + end, input.end());
            if (fails(smaller)) {
                input = std::move(smaller);  // the next block has moved to `at`
                removed = true;
            } else {
                at = end;
            }
        }
        if (block > 1) block /= 2;
        else if (!removed) break;  // a whole pass over single items removed nothing
    }
    return input;
}
