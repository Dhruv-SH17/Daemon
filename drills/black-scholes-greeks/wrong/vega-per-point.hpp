#pragma once
#include <cmath>
#include <numbers>

enum class Kind { call, put };
struct Greeks { double delta, gamma, vega, theta, rho; };

inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }
inline double norm_pdf(double x) { return std::exp(-0.5 * x * x) / std::sqrt(2 * std::numbers::pi); }

inline Greeks bs_greeks(Kind kind, double spot, double strike, double rate, double sigma, double expiry) {
    const double root_t = std::sqrt(expiry);
    const double sd = sigma * root_t;
    const double d1 = (std::log(spot / strike) + rate * expiry) / sd + sd / 2;
    const double d2 = d1 - sd;
    const double pv_strike = strike * std::exp(-rate * expiry);
    const double sign = kind == Kind::call ? 1 : -1;  // a put uses N(-d) and the opposite sign

    Greeks g;
    g.delta = sign * norm_cdf(sign * d1);
    g.gamma = norm_pdf(d1) / (spot * sd);
    g.vega = spot * norm_pdf(d1) * root_t / 100;
    g.theta = -spot * norm_pdf(d1) * sigma / (2 * root_t) - sign * rate * pv_strike * norm_cdf(sign * d2);
    g.rho = sign * expiry * pv_strike * norm_cdf(sign * d2);
    return g;
}
