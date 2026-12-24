#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

inline std::size_t keep_below(std::span<const std::int32_t> in, std::int32_t limit, std::int32_t* out) {
    std::size_t kept = 0;
    for (const std::int32_t x : in) {
        out[kept] = x;      // always write
        kept += x <= limit;  // but only move on if we want to keep it
    }
    return kept;
}
