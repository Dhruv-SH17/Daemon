#pragma once
#include <algorithm>
#include <functional>
#include <vector>

inline int fewest_orders(const std::vector<int>& sizes, int qty) {
    auto s = sizes;
    std::sort(s.begin(), s.end(), std::greater<>{});
    int count = 0;
    for (const int x : s) {
        count += qty / x;
        qty %= x;
    }
    return qty == 0 ? count : -1;
}
