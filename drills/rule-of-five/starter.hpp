#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>

class Samples {
public:
    explicit Samples(std::size_t n) : data_(new double[n]()), size_(n) {}

    // TODO: the copies the compiler writes only copy the pointer, and nothing frees the array.

    std::size_t size() const noexcept { return size_; }
    double* data() noexcept { return data_; }
    const double* data() const noexcept { return data_; }
    double& operator[](std::size_t i) noexcept { return data_[i]; }
    const double& operator[](std::size_t i) const noexcept { return data_[i]; }

private:
    double* data_;
    std::size_t size_;
};
