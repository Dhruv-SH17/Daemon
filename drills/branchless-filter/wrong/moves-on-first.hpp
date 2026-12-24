#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

inline std::size_t keep_below(std::span<const std::int32_t> in, std::int32_t limit, std::int32_t* out) {
    std::size_t kept = 0;
    for (const std::int32_t x : in) {
        kept += x < limit;
        out[kept] = x;
    }
    return kept;
}
