#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    std::uint64_t high = 1;
    while (!probe(high)) {
        if (high > max_load) return std::nullopt;
        high *= 2;
    }
    std::uint64_t low = high / 2 + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        if (probe(mid)) high = mid;
        else low = mid + 1;
    }
    if (low > max_load) return std::nullopt;
    return low;
}
