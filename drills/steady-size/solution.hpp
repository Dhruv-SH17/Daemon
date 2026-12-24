#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::int64_t best_steady(const std::vector<std::int64_t>& depth) {
    const std::size_t n = depth.size();
    std::vector<std::size_t> open;  // indices whose depth can still extend right; depths increase
    std::int64_t best = 0;
    for (std::size_t i = 0; i <= n; ++i) {
        const std::int64_t now = i < n ? depth[i] : -1;  // a sentinel that closes everything at the end
        while (!open.empty() && depth[open.back()] >= now) {
            const std::int64_t size = depth[open.back()];
            open.pop_back();
            const std::size_t first = open.empty() ? 0 : open.back() + 1;  // just after the last smaller depth
            best = std::max(best, size * static_cast<std::int64_t>(i - first));
        }
        open.push_back(i);
    }
    return best;
}
