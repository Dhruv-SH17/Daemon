#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

struct Params {
    double half_spread;         // distance from the centre to each quote, in ticks. Above 0
    double skew_per_unit;       // ticks to move the centre for each unit held. At least 0
    std::int64_t size;          // normal quantity on each side
    std::int64_t max_position;  // never risk holding more than this, long or short
};
struct Market { std::int64_t best_bid; std::int64_t best_ask; };
struct Quotes { std::int64_t bid, bid_qty, ask, ask_qty; };

inline Quotes make_quotes(const Params& p, double fair, std::int64_t position, Market market) {
    (void)p; (void)fair; (void)position; (void)market;  // TODO
    return {};
}
