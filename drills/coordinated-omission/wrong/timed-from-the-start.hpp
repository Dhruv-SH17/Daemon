#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::vector<std::int64_t> from_schedule(const std::vector<std::int64_t>& service_ns, std::int64_t interval) {
    std::vector<std::int64_t> out;
    out.reserve(service_ns.size());
    std::int64_t due = 0;
    std::int64_t free_at = 0;  // when the previous request finished
    for (const std::int64_t s : service_ns) {
        const std::int64_t start = std::max(due, free_at);
        free_at = start + s;
        out.push_back(free_at - start);
        due += interval;
    }
    return out;
}

inline std::vector<std::int64_t> backfill(const std::vector<std::int64_t>& measured_ns, std::int64_t interval) {
    if (interval <= 0) return measured_ns;
    std::vector<std::int64_t> out;
    out.reserve(measured_ns.size());
    for (const std::int64_t x : measured_ns) {
        out.push_back(x);
        for (std::int64_t hidden = x - interval; hidden >= interval; hidden -= interval) out.push_back(hidden);
    }
    return out;
}
