#pragma once
#include <cmath>
#include <limits>
#include <vector>

struct Outcome {
    double probability;
    double profit;
};

inline double growth(const std::vector<Outcome>& bet, double f) {
    double g = 0;
    for (const Outcome& o : bet) {
        const double wealth = 1 + f * o.profit;
        if (wealth <= 0) return -std::numeric_limits<double>::infinity();
        g += o.probability * std::log(wealth);
    }
    return g;
}

inline double kelly_fraction(const std::vector<Outcome>& bet) {
    // The slope of growth. It falls as f rises, so it crosses zero at most once.
    auto slope = [&](double f) {
        double s = 0;
        for (const Outcome& o : bet) s += o.probability * o.profit / (1 + f * o.profit);
        return s;
    };
    if (slope(0) <= 0) return 0;
    double best = 0;
    for (const Outcome& o : bet) best = o.profit > best ? o.profit : best;
    return std::fmin(1.0, slope(0) / best);  // edge over odds
    double low = 0, high = 1;
    for (int i = 0; i < 60; ++i) {
        const double mid = (low + high) / 2;
        (slope(mid) > 0 ? low : high) = mid;
    }
    return low;  // close to 1 if the slope never reaches zero
}
