#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// The first index whose timestamp is at least x, or ts.size() if there's none.
inline std::size_t first_at_or_after(const std::vector<std::int64_t>& ts, std::int64_t x) {
    std::size_t lo = 0, hi = ts.size();  // the answer is always in [lo, hi]
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (ts[mid] == x) return mid;  // BUG: not necessarily the first
        if (ts[mid] > x) hi = mid;
        else lo = mid + 1;           // mid can't be
    }
    return lo;
}

inline std::pair<std::size_t, std::size_t> time_range(const std::vector<std::int64_t>& ts, std::int64_t from, std::int64_t to) {
    return {first_at_or_after(ts, from), first_at_or_after(ts, to)};
}
