#pragma once
class MarketMaker {
public:
    MarketMaker(double low, double high, double p_high, double informed) {
        (void)low; (void)high; (void)p_high; (void)informed;  // TODO
    }
    double fair() const { return 0; }  // TODO
    double ask() const { return 0; }   // TODO
    double bid() const { return 0; }   // TODO
    void on_buy() {}                   // TODO
    void on_sell() {}                  // TODO
};
