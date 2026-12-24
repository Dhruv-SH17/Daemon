#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>

inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }

inline double hedged_call_pnl(std::span<const double> path, double strike, double sigma, double expiry) {
    const std::size_t n = path.size() - 1;
    const auto d1 = [&](double spot, double t) {
        const double sd = sigma * std::sqrt(t);
        return std::log(spot / strike) / sd + sd / 2;
    };

    const double first = d1(path[0], expiry);
    double pnl = path[0] * norm_cdf(first) - strike * norm_cdf(first - sigma * std::sqrt(expiry));  // the price received
    for (std::size_t i = 0; i < n; ++i) {
        const double remaining = expiry * static_cast<double>(n - i) / static_cast<double>(n);
        const double delta = norm_cdf(d1(path[i + 1], remaining));
        pnl += delta * (path[i + 1] - path[i]);  // the hedge's gain until the next adjustment
    }
    return pnl - std::max(path[n] - strike, 0.0);
}
