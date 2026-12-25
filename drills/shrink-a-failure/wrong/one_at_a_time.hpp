#pragma once
#include <cstddef>
#include <functional>
#include <vector>

// Correct, but calls `fails` thousands of times.
std::vector<int> shrink(std::vector<int> input,
                        const std::function<bool(const std::vector<int>&)>& fails) {
    for (bool removed = true; removed;) {
        removed = false;
        for (std::size_t i = 0; i < input.size();) {
            std::vector<int> smaller = input;
            smaller.erase(smaller.begin() + static_cast<std::ptrdiff_t>(i));
            if (fails(smaller)) input = smaller, removed = true; else ++i;
        }
    }
    return input;
}
