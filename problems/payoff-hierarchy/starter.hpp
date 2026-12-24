#pragma once
#include <memory>

class Payoff {
public:
    // TODO: what else does a safe polymorphic base class need?
    virtual double operator()(double spot) const = 0;
    virtual std::unique_ptr<Payoff> clone() const = 0;
};

// Owns a private copy of any payoff, and behaves like a value.
class PayoffValue {
public:
    PayoffValue(const Payoff& payoff) {
        // TODO
        (void)payoff;
    }

    // TODO: copy and move operations

    double operator()(double spot) const {
        // TODO
        (void)spot;
        return 0.0;
    }

private:
    // TODO
};

class Call : public Payoff {
public:
    explicit Call(double strike) {
        // TODO
        (void)strike;
    }
    double operator()(double spot) const override {
        // TODO
        (void)spot;
        return 0.0;
    }
    std::unique_ptr<Payoff> clone() const override {
        // TODO
        return nullptr;
    }
};

class Put : public Payoff {
public:
    explicit Put(double strike) {
        // TODO
        (void)strike;
    }
    double operator()(double spot) const override {
        // TODO
        (void)spot;
        return 0.0;
    }
    std::unique_ptr<Payoff> clone() const override {
        // TODO
        return nullptr;
    }
};

// Pays `payout` if spot >= strike.
class Digital : public Payoff {
public:
    Digital(double strike, double payout) {
        // TODO
        (void)strike;
        (void)payout;
    }
    double operator()(double spot) const override {
        // TODO
        (void)spot;
        return 0.0;
    }
    std::unique_ptr<Payoff> clone() const override {
        // TODO
        return nullptr;
    }
};

// Pays long_leg - short_leg.
class Spread : public Payoff {
public:
    Spread(const Payoff& long_leg, const Payoff& short_leg) {
        // TODO
        (void)long_leg;
        (void)short_leg;
    }
    double operator()(double spot) const override {
        // TODO
        (void)spot;
        return 0.0;
    }
    std::unique_ptr<Payoff> clone() const override {
        // TODO
        return nullptr;
    }
};
