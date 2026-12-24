#pragma once
#include <cmath>
#include <initializer_list>

struct Quote { double bid; double ask; };
enum class Trade { none, conversion, reversal };
struct Result { Trade trade; double profit; };

inline Result check_parity(Quote call, Quote put, Quote stock, double strike, double rate, double expiry) {
    for (Quote* q : {&call, &put, &stock}) q->bid = q->ask = (q->bid + q->ask) / 2;
    const double strike_today = strike * std::exp(-rate * expiry);
    const double conversion = strike_today - (stock.ask + put.ask - call.bid);
    const double reversal = (stock.bid + put.bid - call.ask) - strike_today;
    if (conversion > 1e-9) return {Trade::conversion, conversion};
    if (reversal > 1e-9) return {Trade::reversal, reversal};
    return {Trade::none, 0};
}
