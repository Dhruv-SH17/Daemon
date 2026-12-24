#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

enum class Kind { call, put };
enum class Style { european, american };  // american: can be exercised at any time

inline double binomial_price(Kind kind, Style style, double spot, double strike,
                             double rate, double sigma, double expiry, int steps) {
    const double dt = expiry / steps;
    const double u = std::exp(sigma * std::sqrt(dt));
    const double d = 1 / u;
    const double p = (std::exp(rate * dt) - d) / (u - d);
    const double discount = std::exp(-rate * dt);

    const auto payoff = [&](int ups, int step) {
        const double s = spot * std::pow(u, 2 * ups - step);
        return std::max(kind == Kind::call ? s - strike : strike - s, 0.0);
    };

    // value[i] is the option's value at the current step, after i ups.
    std::vector<double> value(static_cast<std::size_t>(steps) + 1);
    for (int i = 0; i <= steps; ++i) value[static_cast<std::size_t>(i)] = payoff(i, steps);
    for (int step = steps - 1; step >= 0; --step) {
        for (int i = 0; i <= step; ++i) {
            const auto k = static_cast<std::size_t>(i);
            value[k] = discount * (p * value[k + 1] + (1 - p) * value[k]);
            if (style == Style::american) value[k] = std::max(value[k], payoff(i, step));
        }
    }
    return value[0];
}
