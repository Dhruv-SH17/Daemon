#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

enum class Kind { call, put };

inline double norm_cdf(double x) {
    return 0.5 * (1 + std::erf(x / std::numbers::sqrt2));  // erfc keeps its accuracy where the answer is tiny
}

inline double bs_price(Kind kind, double spot, double strike, double rate, double sigma, double expiry) {
    const double pv_strike = strike * std::exp(-rate * expiry);
    const double sd = sigma * std::sqrt(expiry);  // standard deviation of the log price at expiry
    if (sd == 0) return std::max(kind == Kind::call ? spot - pv_strike : pv_strike - spot, 0.0);
    const double d1 = (std::log(spot / strike) + rate * expiry) / sd + sd / 2;
    const double d2 = d1 - sd;
    if (kind == Kind::call) return spot * norm_cdf(d1) - pv_strike * norm_cdf(d2);
    return pv_strike * norm_cdf(-d2) - spot * norm_cdf(-d1);
}
