#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

inline std::int64_t cheapest(const std::vector<std::vector<std::int64_t>>& cost) {
    std::vector<std::size_t> p(cost.size());
    std::iota(p.begin(), p.end(), std::size_t{0});
    std::int64_t best = INT64_MAX;
    do {
        std::int64_t sum = 0;
        for (std::size_t i = 0; i < p.size(); ++i) sum += cost[i][p[i]];
        best = std::min(best, sum);
    } while (std::next_permutation(p.begin(), p.end()));
    return best;
}
