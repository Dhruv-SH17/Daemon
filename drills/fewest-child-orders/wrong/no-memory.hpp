#pragma once
#include <algorithm>
#include <vector>

inline int fewest_orders(const std::vector<int>& sizes, int qty) {
    if (qty == 0) return 0;
    int best = -1;
    for (const int s : sizes) {
        if (s > qty) continue;
        const int rest = fewest_orders(sizes, qty - s);
        if (rest >= 0 && (best < 0 || rest + 1 < best)) best = rest + 1;
    }
    return best;
}
