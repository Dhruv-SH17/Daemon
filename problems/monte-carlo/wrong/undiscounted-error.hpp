#pragma once
#include <algorithm>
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

namespace detail {

// Turns a normal draw into a discounted payoff. Everything that doesn't depend on the draw is computed once.
class DiscountedPayoff {
public:
    explicit DiscountedPayoff(const Option& o)
        : sign_(o.type == OptionType::Call ? 1.0 : -1.0),
          strike_(o.strike),
          drifted_spot_(o.spot * std::exp((o.rate - 0.5 * o.vol * o.vol) * o.expiry)),
          vol_sqrt_t_(o.vol * std::sqrt(o.expiry)),
          discount_(std::exp(-o.rate * o.expiry)) {}

    double operator()(double z) const {
        const double final_spot = drifted_spot_ * std::exp(vol_sqrt_t_ * z);
        return std::max(sign_ * (final_spot - strike_), 0.0);
    }

    double discount() const { return discount_; }

private:
    double sign_, strike_, drifted_spot_, vol_sqrt_t_, discount_;
};

// Mean and standard error of n independent samples, by Welford's method.
template <class Sampler>
McResult estimate(std::size_t n, Sampler&& next_sample) {
    if (n < 2) throw std::invalid_argument("a standard error needs at least two samples");
    double mean = 0.0, m2 = 0.0;
    for (std::size_t i = 1; i <= n; ++i) {
        const double x = next_sample();
        const double delta = x - mean;
        mean += delta / static_cast<double>(i);
        m2 += delta * (x - mean);
    }
    const double count = static_cast<double>(n);
    return {mean, std::sqrt(m2 / (count - 1.0) / count)};
}

}  // namespace detail

// One sample per draw.
template <class NormalSource>
McResult mc_price(const Option& o, std::size_t paths, NormalSource&& next_normal) {
    const detail::DiscountedPayoff payoff(o);
    auto r = detail::estimate(paths, [&] { return payoff(next_normal()); });
    r.price *= payoff.discount();  // BUG: the error needs discounting too
    return r;
}

// One sample per draw: the average of the discounted payoffs for z and -z.
template <class NormalSource>
McResult mc_price_antithetic(const Option& o, std::size_t pairs, NormalSource&& next_normal) {
    const detail::DiscountedPayoff payoff(o);
    auto r = detail::estimate(pairs, [&] {
        const double z = next_normal();
        return 0.5 * (payoff(z) + payoff(-z));  // the two halves are correlated, so they make one sample
    });
    r.price *= payoff.discount();
    return r;
}
