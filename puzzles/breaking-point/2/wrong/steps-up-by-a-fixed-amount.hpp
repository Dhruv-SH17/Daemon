#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    std::uint64_t fine = 0, high = std::min<std::uint64_t>(100, max_load);
    while (!probe(high)) {
        if (high == max_load) return std::nullopt;
        fine = high;
        high = std::min(high + 100, max_load);
    }
    std::uint64_t low = fine + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        if (probe(mid)) high = mid;
        else low = mid + 1;
    }
    return low;
}
