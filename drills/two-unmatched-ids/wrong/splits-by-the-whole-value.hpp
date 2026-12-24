#pragma once
#include <cstdint>
#include <utility>
#include <vector>

inline std::pair<std::uint64_t, std::uint64_t> unmatched(const std::vector<std::uint64_t>& ids) {
    std::uint64_t both = 0;
    for (const auto id : ids) both ^= id;  // pairs cancel, which leaves a ^ b
    const std::uint64_t bit = both & (~both + 1);  // the lowest bit where a and b differ
    std::uint64_t a = 0;
    for (const auto id : ids)
        if (id & both) a ^= id;  // this group holds only one of the two
    const std::uint64_t b = both ^ a;
    return a < b ? std::pair{a, b} : std::pair{b, a};
}
