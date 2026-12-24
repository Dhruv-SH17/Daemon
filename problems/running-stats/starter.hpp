#pragma once
#include <cstdint>
#include <stdexcept>

class RunningStats {
public:
    void add(double x) {
        // TODO
        (void)x;
    }

    // Afterwards this object has also seen every value that `other` has seen.
    void merge(const RunningStats& other) {
        // TODO
        (void)other;
    }

    std::uint64_t count() const {
        // TODO
        return 0;
    }

    double mean() const {
        // TODO
        return 0.0;
    }

    // Sample variance (divides by count - 1).
    double variance() const {
        // TODO
        return 0.0;
    }

private:
    // TODO
};

class Ewma {
public:
    explicit Ewma(double half_life_ns) {
        // TODO
        (void)half_life_ns;
    }

    void add(std::int64_t t_ns, double x) {
        // TODO
        (void)t_ns;
        (void)x;
    }

    double value() const {
        // TODO
        return 0.0;
    }

private:
    // TODO
};
