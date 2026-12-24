#pragma once
#include <algorithm>
#include <cstdint>
#include <span>

struct Exchange { std::int64_t t1, t2, t3, t4; };

// there = t2 - t1 = delay out + offset
// back  = t4 - t3 = delay back - offset
inline std::int64_t path_delay_ns(const Exchange& e) {
    return ((e.t2 - e.t1) + (e.t4 - e.t3)) / 2;
}

inline std::int64_t offset_ns(const Exchange& e, std::int64_t asymmetry_ns = 0) {
    return static_cast<std::int64_t>((static_cast<double>(e.t2) - static_cast<double>(e.t1) - static_cast<double>(e.t4) + static_cast<double>(e.t3) - static_cast<double>(asymmetry_ns)) / 2);
}

inline std::int64_t best_offset_ns(std::span<const Exchange> exchanges) {
    // The quickest exchange spent the least time in queues, so it's the most symmetric.
    return offset_ns(*std::ranges::min_element(exchanges, {}, path_delay_ns));
}
