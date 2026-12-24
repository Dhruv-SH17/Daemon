#pragma once
#include <cstdint>
#include <span>

struct Exchange { std::int64_t t1, t2, t3, t4; };

inline std::int64_t path_delay_ns(const Exchange& e) {
    (void)e;  // TODO
    return 0;
}

inline std::int64_t offset_ns(const Exchange& e, std::int64_t asymmetry_ns = 0) {
    (void)e, (void)asymmetry_ns;  // TODO
    return 0;
}

inline std::int64_t best_offset_ns(std::span<const Exchange> exchanges) {
    (void)exchanges;  // TODO
    return 0;
}
