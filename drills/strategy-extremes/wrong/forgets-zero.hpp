#pragma once
#include <algorithm>
#include <optional>
#include <span>

enum class Kind { call, put, stock };

struct Leg {
    Kind kind;
    double strike;   // ignored for stock
    int qty;         // positive if bought, negative if sold
    double premium;  // price paid or received per unit. For stock, its price
};

inline double profit_at(std::span<const Leg> legs, double spot) {
    double total = 0;
    for (const Leg& l : legs) {
        double value = spot;
        if (l.kind == Kind::call) value = std::max(spot - l.strike, 0.0);
        if (l.kind == Kind::put) value = std::max(l.strike - spot, 0.0);
        total += l.qty * (value - l.premium);
    }
    return total;
}

struct Extremes {
    std::optional<double> best;   // nullopt if the profit is unlimited
    std::optional<double> worst;  // nullopt if the loss is unlimited
};

inline Extremes extremes(std::span<const Leg> legs) {
    // The profit is piecewise linear, so its extremes are at 0, at a strike, or out at infinity.
    double best = profit_at(legs, legs.empty() ? 0 : legs[0].strike), worst = best;
    long slope = 0;  // above the highest strike
    for (const Leg& l : legs) {
        if (l.kind != Kind::put) slope += l.qty;
        if (l.kind == Kind::stock) continue;
        const double p = profit_at(legs, l.strike);
        best = std::max(best, p);
        worst = std::min(worst, p);
    }
    Extremes e{best, worst};
    if (slope > 0) e.best.reset();
    if (slope < 0) e.worst.reset();
    return e;
}
