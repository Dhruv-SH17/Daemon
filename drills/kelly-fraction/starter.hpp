#pragma once
#include <vector>

struct Outcome {
    double probability;
    double profit;
};

inline double growth(const std::vector<Outcome>& bet, double f) {
    (void)bet; (void)f;
    return 0;  // TODO
}

inline double kelly_fraction(const std::vector<Outcome>& bet) {
    (void)bet;
    return -1;  // TODO
}
