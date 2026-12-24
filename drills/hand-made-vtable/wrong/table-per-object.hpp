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

struct Forward : Payoff {
    double strike;
};
struct Call : Payoff {
    double strike;
};

// One table per class. The functions know the real type, so the casts are safe.
inline constexpr PayoffTable kForwardTable{
    [](const Payoff* self, double spot) { return spot - static_cast<const Forward*>(self)->strike; },
    [](Payoff* self) { delete static_cast<Forward*>(self); }};

inline constexpr PayoffTable kCallTable{
    [](const Payoff* self, double spot) { return std::max(spot - static_cast<const Call*>(self)->strike, 0.0); },
    [](Payoff* self) { delete static_cast<Call*>(self); }};

inline Payoff* make_forward(double strike) { return new Forward{{&kForwardTable}, strike}; }
inline Payoff* make_call(double strike) { return new Call{{new PayoffTable(kCallTable)}, strike}; }

inline double value(const Payoff* p, double spot) { return p->table->value(p, spot); }

inline void destroy(Payoff* p) {
    if (p) p->table->destroy(p);
}
