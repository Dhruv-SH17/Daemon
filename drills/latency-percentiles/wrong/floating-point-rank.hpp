#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

struct LatencySummary {
    std::int64_t p50, p99, p999, max;
};

inline std::int64_t percentile(const std::vector<std::int64_t>& sorted, int permille) {
    if (sorted.empty()) throw std::invalid_argument("no samples");
    // Nearest rank, counted from 1 and rounded up. Integers keep it exact.
    const auto rank = static_cast<std::size_t>(std::ceil(permille / 1000.0 * static_cast<double>(sorted.size())));
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

inline LatencySummary summarise(std::vector<std::int64_t> samples) {
    std::sort(samples.begin(), samples.end());
    return {percentile(samples, 500), percentile(samples, 990), percentile(samples, 999), percentile(samples, 1000)};
}
