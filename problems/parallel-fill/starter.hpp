#pragma once
#include <cstdint>
#include <vector>

struct Venue {
    std::int64_t latency;  // time before it starts filling
    std::int64_t per_lot;  // time to fill each lot
};

struct FillPlan {
    std::int64_t time;                // when the last lot is filled
    std::vector<std::int64_t> lots;   // how many go to each venue
};

inline FillPlan fastest_fill(const std::vector<Venue>& venues, std::int64_t lots) {
    (void)venues, (void)lots;  // TODO
    return {0, {}};
}
