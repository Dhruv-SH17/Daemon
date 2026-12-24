#pragma once
#include <cstdint>
#include <functional>
#include <queue>
#include <utility>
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
    std::priority_queue<std::pair<std::int64_t, std::size_t>, std::vector<std::pair<std::int64_t, std::size_t>>, std::greater<>> next;
    for (std::size_t i = 0; i < venues.size(); ++i) next.emplace(venues[i].latency + venues[i].per_lot, i);
    FillPlan plan{0, std::vector<std::int64_t>(venues.size(), 0)};
    for (; lots > 0; --lots) {
        const auto [t, i] = next.top();
        next.pop();
        plan.time = t;
        ++plan.lots[i];
        next.emplace(t + venues[i].per_lot, i);
    }
    return plan;
}
