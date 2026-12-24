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
    (void)legs; (void)spot;  // TODO
    return 0;
}

struct Extremes {
    std::optional<double> best;   // nullopt if the profit is unlimited
    std::optional<double> worst;  // nullopt if the loss is unlimited
};

inline Extremes extremes(std::span<const Leg> legs) {
    (void)legs;  // TODO
    return {};
}
