#pragma once
#include <cstdint>
#include <functional>
#include <optional>

using Probe = std::function<bool(std::uint64_t load)>;  // true if the system broke

// Returns the lowest load that breaks the system.
inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load) {
    (void)probe, (void)max_load;
    return 0;  // TODO
}
