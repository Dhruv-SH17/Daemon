#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

enum class OptionType { Call, Put };

struct Option {
    OptionType type;
    double spot;
    double strike;
    double rate;    // continuously compounded
    double expiry;  // in years
};

namespace detail {

// erfc keeps its relative accuracy in the lower tail, where 1 + erf(x) would cancel.
inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }
inline double norm_pdf(double x) {
    return std::exp(-0.5 * x * x) * std::numbers::inv_sqrtpi / std::numbers::sqrt2;
}

struct PriceVega { double price, vega; };

// Requires sigma > 0. df is the discount factor, exp(-r * T).
inline PriceVega price_vega(const Option& o, double df, double sigma) {
    const double sqrt_t = std::sqrt(o.expiry), sd = sigma * sqrt_t;
    const double d1 = (std::log(o.spot / o.strike) + o.rate * o.expiry) / sd + 0.5 * sd;
    const double d2 = d1 - sd;
    const double price = o.type == OptionType::Call
                             ? o.spot * norm_cdf(d1) - o.strike * df * norm_cdf(d2)
                             : o.strike * df * norm_cdf(-d2) - o.spot * norm_cdf(-d1);
    return {price, o.spot * norm_pdf(d1) * sqrt_t};
}

inline double lower_bound(const Option& o, double df) {
    (void)df;
    const double forward_value = o.spot - o.strike;  // BUG: ignores discounting
    return std::max(o.type == OptionType::Call ? forward_value : -forward_value, 0.0);
}

}  // namespace detail

// Black-Scholes price. With sigma == 0, returns the lower no-arbitrage bound.
inline double bs_price(const Option& o, double sigma) {
    const double df = std::exp(-o.rate * o.expiry);
    return sigma > 0 ? detail::price_vega(o, df, sigma).price : detail::lower_bound(o, df);
}

// The volatility in (0, 5] that reproduces `price`, or nullopt if there isn't one.
inline std::optional<double> implied_vol(const Option& o, double price) {
    constexpr double kMaxVol = 5.0, kPriceTol = 1e-10;
    constexpr int kMaxIter = 100;

    const double df = std::exp(-o.rate * o.expiry);
    const double upper = o.type == OptionType::Call ? o.spot : o.strike * df;
    if (!(price > detail::lower_bound(o, df) && price < upper)) return std::nullopt;  // also catches NaN
    if (detail::price_vega(o, df, kMaxVol).price < price) return std::nullopt;

    double lo = 0.0, hi = kMaxVol;  // the answer always stays inside [lo, hi]
    // Start where vega peaks as a function of sigma, or at 10% if that's near zero.
    const double log_moneyness = std::log(o.spot / o.strike) + o.rate * o.expiry;
    double sigma = std::clamp(std::sqrt(2.0 * std::abs(log_moneyness) / o.expiry), 0.1, 0.5 * kMaxVol);

    for (int i = 0; i < kMaxIter; ++i) {
        const auto [model, vega] = detail::price_vega(o, df, sigma);
        const double error = model - price;
        if (std::abs(error) <= kPriceTol) break;
        (error > 0 ? hi : lo) = sigma;
        double next = sigma - error / vega;
        if (!(next > lo && next < hi)) next = 0.5 * (lo + hi);  // also catches vega == 0
        sigma = next;
    }
    return sigma;
}
