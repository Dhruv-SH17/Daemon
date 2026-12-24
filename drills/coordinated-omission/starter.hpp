#pragma once
#include <cstdint>
#include <vector>

inline std::vector<std::int64_t> from_schedule(const std::vector<std::int64_t>& service_ns, std::int64_t interval) {
    (void)interval;  // TODO
    return service_ns;
}

inline std::vector<std::int64_t> backfill(const std::vector<std::int64_t>& measured_ns, std::int64_t interval) {
    (void)interval;  // TODO
    return measured_ns;
}
