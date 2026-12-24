#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

struct Interval {
    std::int64_t start;
    std::int64_t end;
    bool operator==(const Interval&) const = default;
};

inline std::vector<Interval> merge_outages(std::vector<Interval> reports) {
    std::sort(reports.begin(), reports.end(), [](const Interval& a, const Interval& b) { return a.start < b.start; });
    std::vector<Interval> out;
    for (const Interval& r : reports) {
        if (!out.empty() && r.start <= out.back().end) out.back().end = std::max(out.back().end, r.end);
        else out.push_back(r);
    }
    return out;
}
