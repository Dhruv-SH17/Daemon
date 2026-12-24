#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

struct Arrival {
    std::uint64_t time_ps;
    std::uint32_t bytes;
};

struct PortResult {
    std::vector<std::optional<std::uint64_t>> departures;
    std::uint64_t peak_bytes = 0;
};

inline PortResult simulate_port(std::span<const Arrival> arrivals, std::uint64_t ps_per_byte,
                                std::uint64_t buffer_bytes) {
    (void)arrivals, (void)ps_per_byte, (void)buffer_bytes;  // TODO
    return {};
}
