#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

enum class Kind { call, put };

inline double norm_cdf(double x) {
    (void)x;  // TODO
    return 0;
}

inline double bs_price(Kind kind, double spot, double strike, double rate, double sigma, double expiry) {
    (void)kind; (void)spot; (void)strike; (void)rate; (void)sigma; (void)expiry;  // TODO
    return 0;
}
