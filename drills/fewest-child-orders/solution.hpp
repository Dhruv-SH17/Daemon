#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

inline int fewest_orders(const std::vector<int>& sizes, int qty) {
    const int none = qty + 1;  // more than any real answer
    std::vector<int> best(static_cast<std::size_t>(qty) + 1, none);  // best[q]: fewest orders for q
    best[0] = 0;
    for (int q = 1; q <= qty; ++q)
        for (const int s : sizes)
            if (s <= q) best[static_cast<std::size_t>(q)] = std::min(best[static_cast<std::size_t>(q)], best[static_cast<std::size_t>(q - s)] + 1);
    return best.back() == none ? -1 : best.back();
}
