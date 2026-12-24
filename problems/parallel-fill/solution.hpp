#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

struct Venue {
    std::int64_t latency;  // time before it starts filling
    std::int64_t per_lot;  // time to fill each lot
};

struct FillPlan {
    std::int64_t time;                // when the last lot is filled
    std::vector<std::int64_t> lots;   // how many go to each venue
};

// The lots a venue can fill by time t.
inline std::int64_t capacity(const Venue& v, std::int64_t t) { return t <= v.latency ? 0 : (t - v.latency) / v.per_lot; }

inline FillPlan fastest_fill(const std::vector<Venue>& venues, std::int64_t lots) {
    const auto enough = [&](std::int64_t t) {
        std::int64_t left = lots;
        for (const Venue& v : venues) {
            left -= std::min(left, capacity(v, t));  // capped, so nothing can overflow
            if (left == 0) return true;
        }
        return false;
    };

    std::int64_t lo = 1, hi = std::numeric_limits<std::int64_t>::max();
    for (const Venue& v : venues) hi = std::min(hi, v.latency + v.per_lot * lots);  // the best single venue
    while (lo < hi) {
        const std::int64_t mid = lo + (hi - lo) / 2;
        if (enough(mid)) hi = mid;
        else lo = mid + 1;
    }

    FillPlan plan{lo, {}};
    plan.lots.reserve(venues.size());
    for (const Venue& v : venues) {
        plan.lots.push_back(std::min(lots, capacity(v, lo)));
        lots -= plan.lots.back();
    }
    return plan;
}
