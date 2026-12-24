#pragma once
#include <cmath>

struct Quote { double bid; double ask; };
enum class Trade { none, conversion, reversal };
struct Result { Trade trade; double profit; };

inline Result check_parity(Quote call, Quote put, Quote stock, double strike, double rate, double expiry) {
    (void)call; (void)put; (void)stock; (void)strike; (void)rate; (void)expiry;  // TODO
    return {Trade::none, -1};
}
