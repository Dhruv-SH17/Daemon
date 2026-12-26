#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    std::uint64_t high = 1;
    while (high <= max_load && !probe(high)) high *= 2;
    if (high > max_load) return std::nullopt;  // the loads after the last doubling were never tried
    std::uint64_t low = high / 2 + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        if (probe(mid)) high = mid;
        else low = mid + 1;
    }
    return low;
}
