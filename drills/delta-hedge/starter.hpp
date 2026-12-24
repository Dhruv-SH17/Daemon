#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>

inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }

inline double hedged_call_pnl(std::span<const double> path, double strike, double sigma, double expiry) {
    (void)path; (void)strike; (void)sigma; (void)expiry;  // TODO
    return 0;
}
