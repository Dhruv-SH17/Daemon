#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load, int wrong) {
    std::uint64_t low = 1, high = max_load + 1;
    while (low < high) {
        const std::uint64_t mid = low + (high - low) / 2;
        int broke = 0, fine = 0;
        while (broke <= wrong && fine <= wrong) ++(probe(mid) ? broke : fine);
        if (broke > wrong) high = mid;
        else low = mid + 1;
    }
    if (low > max_load) return std::nullopt;
    return low;
}
