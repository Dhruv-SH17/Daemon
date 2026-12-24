#pragma once
#include <cmath>
#include <cstddef>
#include <stdexcept>

enum class OptionType { Call, Put };

struct Option {
    OptionType type;
    double spot;
    double strike;
    double rate;    // continuously compounded
    double vol;     // per year
    double expiry;  // in years
};

struct McResult {
    double price;
    double std_error;
};

// One sample per draw.
template <class NormalSource>
McResult mc_price(const Option& o, std::size_t paths, NormalSource&& next_normal) {
    // TODO
    (void)o;
    (void)paths;
    (void)next_normal;
    return {0.0, 0.0};
}

// One sample per draw: the average of the discounted payoffs for z and -z.
template <class NormalSource>
McResult mc_price_antithetic(const Option& o, std::size_t pairs, NormalSource&& next_normal) {
    // TODO
    (void)o;
    (void)pairs;
    (void)next_normal;
    return {0.0, 0.0};
}
