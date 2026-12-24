#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>

struct LatencySummary {
    std::int64_t p50, p99, p999, max;
};

inline std::int64_t percentile(const std::vector<std::int64_t>& sorted, int permille) {
    (void)sorted, (void)permille;  // TODO
    return 0;
}

inline LatencySummary summarise(std::vector<std::int64_t> samples) {
    (void)samples;  // TODO
    return {};
}
