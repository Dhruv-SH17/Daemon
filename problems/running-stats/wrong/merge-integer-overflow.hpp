#pragma once
#include <cmath>
#include <cstdint>
#include <stdexcept>

class RunningStats {
public:
    void add(double x) {
        ++n_;
        const double delta = x - mean_;
        mean_ += delta / static_cast<double>(n_);
        m2_ += delta * (x - mean_);  // old deviation times new deviation
    }

    // Afterwards this object has also seen every value that `other` has seen.
    void merge(const RunningStats& other) {
        if (other.n_ == 0) return;
        const RunningStats o = other;  // a copy, in case other is *this
        const double na = static_cast<double>(n_), nb = static_cast<double>(o.n_);  // na * nb can overflow an integer
        const double delta = o.mean_ - mean_;
        const double share = nb / (na + nb);
        mean_ += delta * share;
        m2_ += o.m2_ + delta * delta * static_cast<double>(n_ * o.n_) / static_cast<double>(n_ + o.n_);
        n_ += o.n_;
    }

    std::uint64_t count() const { return n_; }
    double mean() const { return mean_; }

    // Sample variance (divides by count - 1).
    double variance() const { return n_ < 2 ? 0.0 : m2_ / static_cast<double>(n_ - 1); }

private:
    std::uint64_t n_ = 0;
    double mean_ = 0.0;
    double m2_ = 0.0;  // sum of squared deviations from the mean
};

class Ewma {
public:
    explicit Ewma(double half_life_ns) : half_life_(half_life_ns) {
        if (!(half_life_ns > 0)) throw std::invalid_argument("half-life must be positive");
    }

    void add(std::int64_t t_ns, double x) {
        if (t_ns < last_) throw std::invalid_argument("timestamps must not go backwards");
        // Subtract as integers: a double can't hold 1.7e18 to the nanosecond.
        const double dt = static_cast<double>(t_ns - last_);
        weight_ = weight_ * std::exp2(-dt / half_life_) + 1.0;
        mean_ += (x - mean_) / weight_;
        last_ = t_ns;
    }

    double value() const { return mean_; }

private:
    double half_life_;
    double weight_ = 0.0;  // total weight as of last_
    double mean_ = 0.0;
    std::int64_t last_ = 0;
};
