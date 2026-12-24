#pragma once
#include <cmath>
#include <numbers>

enum class Kind { call, put };
struct Greeks { double delta, gamma, vega, theta, rho; };

inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }
inline double norm_pdf(double x) { return std::exp(-0.5 * x * x) / std::sqrt(2 * std::numbers::pi); }

inline Greeks bs_greeks(Kind kind, double spot, double strike, double rate, double sigma, double expiry) {
    (void)kind; (void)spot; (void)strike; (void)rate; (void)sigma; (void)expiry;  // TODO
    return {};
}
