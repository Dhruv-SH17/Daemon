#pragma once
class MarketMaker {
public:
    MarketMaker(double low, double high, double p_high, double informed)
        : low_(low), high_(high), p_(p_high), often_((1 + informed) / 2), rarely_((1 - informed) / 2) {}

    double fair() const { return price(p_); }
    double ask() const { return price(after_buy()); }
    double bid() const { return price(after_sell()); }
    void on_buy() { p_ = after_buy(); }
    void on_sell() { p_ = after_sell(); }

private:
    double price(double p) const { return p * high_ + (1 - p) * low_; }
    double after_buy() const { return p_ * often_ / (p_ * often_ + (1 - p_) * rarely_); }
    double after_sell() const { return p_ * rarely_ / (p_ * rarely_ + (1 - p_) * often_); }

    double low_, high_, p_, often_, rarely_;
};
