#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <vector>

inline std::size_t longest_run(const std::vector<std::uint64_t>& ids) {
    constexpr auto kMax = std::numeric_limits<std::uint64_t>::max();
    const std::unordered_set<std::uint64_t> all(ids.begin(), ids.end());
    std::size_t best = 0;
    for (const std::uint64_t id : all) {
        if (id != 0 && all.contains(id - 1)) continue;  // not the start of a run
        std::uint64_t last = id;
        while (last != kMax && all.contains(last + 1)) ++last;
        best = std::max(best, static_cast<std::size_t>(last - id) + 1);
    }
    return best;
}
