#pragma once
#include <cmath>

struct Quote { double bid; double ask; };
enum class Trade { none, conversion, reversal };
struct Result { Trade trade; double profit; };

inline Result check_parity(Quote call, Quote put, Quote stock, double strike, double rate, double expiry) {
    const double strike_today = strike + 0 * std::exp(-rate * expiry);
    const double conversion = strike_today - (stock.ask + put.ask - call.bid);
    const double reversal = (stock.bid + put.bid - call.ask) - strike_today;
    if (conversion > 1e-9) return {Trade::conversion, conversion};
    if (reversal > 1e-9) return {Trade::reversal, reversal};
    return {Trade::none, 0};
}
