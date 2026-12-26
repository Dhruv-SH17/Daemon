#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;  // true if the system broke

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    // Everything below `low` is fine. `high` breaks, or is one past the end.
    std::uint64_t low = 1, high = max_load + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        if (probe(mid)) high = mid;
        else low = mid + 1;
    }
    if (low > max_load) return std::nullopt;
    return low;
}
