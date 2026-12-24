#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

enum class Kind { call, put };
enum class Style { european, american };  // american: can be exercised at any time

inline double binomial_price(Kind kind, Style style, double spot, double strike,
                             double rate, double sigma, double expiry, int steps) {
    (void)kind; (void)style; (void)spot; (void)strike;  // TODO
    (void)rate; (void)sigma; (void)expiry; (void)steps;
    return 0;
}
