#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

// Searches, checks the answer at the end, and starts from the beginning if it was wrong.
inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load, int wrong) {
    const auto certain = [&](std::uint64_t load) {
        int broke = 0, fine = 0;
        while (broke <= wrong && fine <= wrong) ++(probe(load) ? broke : fine);
        return broke > wrong;
    };
    while (true) {
        std::uint64_t low = 1, high = max_load + 1;
        while (low < high) {
            const std::uint64_t mid = low + (high - low) / 2;
            if (probe(mid)) high = mid;
            else low = mid + 1;
        }
        if (low > 1 && certain(low - 1)) continue;
        if (low <= max_load && !certain(low)) continue;
        if (low > max_load) return std::nullopt;
        return low;
    }
}
