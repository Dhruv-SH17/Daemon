#pragma once
#include <cmath>

class MarketMaker {
public:
    MarketMaker(double low, double high, double p_high, double informed)
        : low_(low), high_(high), prior_(std::log(p_high / (1 - p_high))),
          // P(buy | high) / P(buy | low), as a logarithm. A sell has the opposite effect.
          step_(std::log((1 + informed) / (1 - informed))) {}

    double fair() const { return value(net_); }
    double ask() const { return fair() + (high_ - low_) * (std::exp(step_) - 1) / (std::exp(step_) + 1) / 2; }
    double bid() const { return fair() - (high_ - low_) * (std::exp(step_) - 1) / (std::exp(step_) + 1) / 2; }
    void on_buy() { ++net_; }
    void on_sell() { --net_; }

private:
    // Expected value after `net` more buys than sells.
    double value(long long net) const {
        const double log_odds = prior_ + static_cast<double>(net) * step_;
        return low_ + (high_ - low_) / (1 + std::exp(-log_odds));
    }

    double low_, high_, prior_, step_;
    long long net_ = 0;
};
