#pragma once
#include <algorithm>

struct Payoff;

struct PayoffTable {
    double (*value)(const Payoff* self, double spot);
    void (*destroy)(Payoff* self);
};

struct Payoff {
    const PayoffTable* table;
};

// TODO: the Forward and Call structs, and one table for each

inline Payoff* make_forward(double strike) {
    (void)strike;  // TODO
    return nullptr;
}
inline Payoff* make_call(double strike) {
    (void)strike;  // TODO
    return nullptr;
}

inline double value(const Payoff* p, double spot) {
    (void)p, (void)spot;  // TODO
    return 0;
}

inline void destroy(Payoff* p) {
    (void)p;  // TODO
}
