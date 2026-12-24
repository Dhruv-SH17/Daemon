#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <queue>
#include <span>
#include <utility>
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
    PortResult result;
    result.departures.reserve(arrivals.size());
    std::queue<std::pair<std::uint64_t, std::uint32_t>> buffer;  // departure time, bytes
    std::uint64_t used = 0;
    std::uint64_t port_free_at = 0;

    for (const Arrival& a : arrivals) {
        while (!buffer.empty() && buffer.front().first <= a.time_ps) {
            used -= buffer.front().second;
            buffer.pop();
        }
        if (a.bytes > buffer_bytes - used) {
            result.departures.push_back(std::nullopt);
            port_free_at += a.bytes * ps_per_byte;
            continue;
        }
        port_free_at = std::max(port_free_at, a.time_ps) + a.bytes * ps_per_byte;
        buffer.emplace(port_free_at, a.bytes);
        used += a.bytes;
        result.peak_bytes = std::max(result.peak_bytes, used);
        result.departures.push_back(port_free_at);
    }
    return result;
}
