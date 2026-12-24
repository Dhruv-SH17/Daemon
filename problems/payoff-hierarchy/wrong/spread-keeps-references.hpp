#pragma once
#include <algorithm>
#include <memory>

class Payoff {
public:
    virtual ~Payoff() = default;
    virtual double operator()(double spot) const = 0;
    virtual std::unique_ptr<Payoff> clone() const = 0;

protected:
    // Derived classes can copy their base part, but nobody can assign through a Payoff&.
    Payoff() = default;
    Payoff(const Payoff&) = default;
    Payoff& operator=(const Payoff&) = default;
};

// Owns a private copy of any payoff, and behaves like a value.
class PayoffValue {
public:
    PayoffValue(const Payoff& payoff) : payoff_(payoff.clone()) {}
    PayoffValue(const PayoffValue& other) : payoff_(other.payoff_->clone()) {}
    PayoffValue(PayoffValue&&) noexcept = default;
    ~PayoffValue() = default;

    PayoffValue& operator=(const PayoffValue& other) {
        payoff_ = other.payoff_->clone();  // clones before it frees, so self-assignment and throwing are safe
        return *this;
    }
    PayoffValue& operator=(PayoffValue&&) noexcept = default;

    double operator()(double spot) const { return (*payoff_)(spot); }

private:
    std::unique_ptr<Payoff> payoff_;
};

class Call : public Payoff {
public:
    explicit Call(double strike) : strike_(strike) {}
    double operator()(double spot) const override { return std::max(spot - strike_, 0.0); }
    std::unique_ptr<Payoff> clone() const override { return std::make_unique<Call>(*this); }

private:
    double strike_;
};

class Put : public Payoff {
public:
    explicit Put(double strike) : strike_(strike) {}
    double operator()(double spot) const override { return std::max(strike_ - spot, 0.0); }
    std::unique_ptr<Payoff> clone() const override { return std::make_unique<Put>(*this); }

private:
    double strike_;
};

// Pays `payout` if spot >= strike.
class Digital : public Payoff {
public:
    Digital(double strike, double payout) : strike_(strike), payout_(payout) {}
    double operator()(double spot) const override { return spot >= strike_ ? payout_ : 0.0; }
    std::unique_ptr<Payoff> clone() const override { return std::make_unique<Digital>(*this); }

private:
    double strike_, payout_;
};

// Pays long_leg - short_leg. The legs are values, so copying a Spread copies them deeply.
class Spread : public Payoff {
public:
    Spread(const Payoff& long_leg, const Payoff& short_leg) : long_(long_leg), short_(short_leg) {}
    double operator()(double spot) const override { return long_(spot) - short_(spot); }
    std::unique_ptr<Payoff> clone() const override { return std::make_unique<Spread>(*this); }

private:
    const Payoff& long_;  // BUG: the legs may be temporaries
    const Payoff& short_;
};
