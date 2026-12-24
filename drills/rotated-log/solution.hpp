#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::ptrdiff_t find_seq(const std::vector<std::uint64_t>& dump, std::uint64_t seq) {
    std::ptrdiff_t lo = 0, hi = std::ssize(dump) - 1;  // seq is in [lo, hi] if it's anywhere
    const auto at = [&](std::ptrdiff_t i) { return dump[static_cast<std::size_t>(i)]; };
    while (lo <= hi) {
        const std::ptrdiff_t mid = lo + (hi - lo) / 2;
        if (at(mid) == seq) return mid;
        if (at(lo) <= at(mid)) {  // no drop in [lo, mid]
            if (at(lo) <= seq && seq < at(mid)) hi = mid - 1;
            else lo = mid + 1;
        } else {  // no drop in [mid, hi]
            if (at(mid) < seq && seq <= at(hi)) lo = mid + 1;
            else hi = mid - 1;
        }
    }
    return -1;
}
