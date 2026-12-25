#pragma once
#include <functional>
#include <vector>

std::vector<int> shrink(std::vector<int> input,
                        const std::function<bool(const std::vector<int>&)>& fails) {
    (void)fails;
    return input;  // TODO
}
