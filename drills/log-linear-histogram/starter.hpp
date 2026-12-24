#pragma once
#include <cstdint>

class LatencyHistogram {
public:
    void record(std::uint64_t value) {
        (void)value;  // TODO
    }
    std::uint64_t count() const {
        return 0;  // TODO
    }
    std::uint64_t percentile(int permille) const {
        (void)permille;  // TODO
        return 0;
    }
    void merge(const LatencyHistogram& other) {
        (void)other;  // TODO
    }
};
