#pragma once
#include <cstdint>
#include <vector>

struct Interval {
    std::int64_t start;
    std::int64_t end;
    bool operator==(const Interval&) const = default;
};

inline std::vector<Interval> merge_outages(std::vector<Interval> reports) {
    (void)reports;  // TODO
    return {};
}
