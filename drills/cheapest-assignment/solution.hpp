#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

inline std::int64_t cheapest(const std::vector<std::vector<std::int64_t>>& cost) {
    const std::size_t n = cost.size();
    const std::uint32_t all = (std::uint32_t{1} << n) - 1;
    // best[used]: the lowest cost of placing the first popcount(used) orders in exactly those venues.
    std::vector<std::int64_t> best(std::size_t{all} + 1, std::numeric_limits<std::int64_t>::max());
    best[0] = 0;
    for (std::uint32_t used = 0; used < all; ++used) {
        const auto order = static_cast<std::size_t>(std::popcount(used));  // the next one to place
        for (std::size_t v = 0; v < n; ++v) {
            const std::uint32_t bit = std::uint32_t{1} << v;
            if (used & bit) continue;
            best[used | bit] = std::min(best[used | bit], best[used] + cost[order][v]);
        }
    }
    return best[all];
}
