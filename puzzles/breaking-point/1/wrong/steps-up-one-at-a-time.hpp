#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    for (std::uint64_t load = 1; load <= max_load; ++load)
        if (probe(load)) return load;
    return std::nullopt;
}
