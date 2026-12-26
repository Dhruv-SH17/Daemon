#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;  // true if the system broke

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    // Double the load until it breaks. Everything up to `fine` is fine.
    std::uint64_t fine = 0, high = 1;
    while (!probe(high)) {
        if (high == max_load) return std::nullopt;
        fine = high;
        high = high > max_load / 2 ? max_load : high * 2;
    }
    // Everything below `low` is fine, and `high` breaks.
    std::uint64_t low = fine + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        if (probe(mid)) high = mid;
        else low = mid + 1;
    }
    return low;
}
