#pragma once
#include <cmath>
#include <cstdint>
#include <stdexcept>

class RunningStats {
public:
    void add(double x) {
        ++n_;
        sum_ += x;
        sq_ += x * x;
    }

    // Afterwards this object has also seen every value that `other` has seen.
    void merge(const RunningStats& other) {
        sum_ += other.sum_;
        sq_ += other.sq_;
        n_ += other.n_;
    }

    std::uint64_t count() const { return n_; }
    double mean() const { return n_ ? sum_ / static_cast<double>(n_) : 0.0; }

    // Sample variance (divides by count - 1).
    double variance() const {
        if (n_ < 2) return 0.0;
        const double n = static_cast<double>(n_);
        return (sq_ - sum_ * sum_ / n) / (n - 1);  // BUG: cancels catastrophically
    }

private:
    std::uint64_t n_ = 0;
    double sum_ = 0.0, sq_ = 0.0;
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
