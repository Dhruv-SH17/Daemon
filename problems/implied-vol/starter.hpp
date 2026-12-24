#pragma once
#include <cmath>
#include <optional>

enum class OptionType { Call, Put };

struct Option {
    OptionType type;
    double spot;
    double strike;
    double rate;    // continuously compounded
    double expiry;  // in years
};

// Black-Scholes price. With sigma == 0, returns the lower no-arbitrage bound.
inline double bs_price(const Option& o, double sigma) {
    // TODO
    (void)o;
    (void)sigma;
    return 0.0;
}

// The volatility in (0, 5] that reproduces `price`, or nullopt if there isn't one.
inline std::optional<double> implied_vol(const Option& o, double price) {
    // TODO
    (void)o;
    (void)price;
    return 0.0;
}
