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
    const double centre = fair - p.skew_per_unit * static_cast<double>(position);
    Quotes q;
    q.bid = static_cast<std::int64_t>(std::floor(centre - p.half_spread));
    q.ask = static_cast<std::int64_t>(std::ceil(centre + p.half_spread));
    q.bid = std::min(q.bid, market.best_ask - 1);
    q.ask = std::max(q.ask, market.best_bid + 1);
    q.bid_qty = std::clamp<std::int64_t>(p.max_position - position, 0, p.size);
    q.ask_qty = std::clamp<std::int64_t>(p.max_position - std::abs(position), 0, p.size);
    return q;
}
