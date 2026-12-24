#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>

class Samples {
public:
    explicit Samples(std::size_t n) : data_(new double[n]()), size_(n) {}

    Samples(const Samples& other) : data_(new double[other.size_]), size_(other.size_) {
        std::copy(other.data_, other.data_ + size_, data_);
    }

    Samples(Samples&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    Samples& operator=(const Samples& other) {
        if (this == &other) return *this;
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        data_ = new double[other.size_];
        size_ = other.size_;
        std::copy(other.data_, other.data_ + size_, data_);
        return *this;
    }

    Samples& operator=(Samples&& other) noexcept {
        Samples taken(std::move(other));
        swap(taken);
        return *this;
    }

    ~Samples() { delete[] data_; }

    void swap(Samples& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
    }

    std::size_t size() const noexcept { return size_; }
    double* data() noexcept { return data_; }
    const double* data() const noexcept { return data_; }
    double& operator[](std::size_t i) noexcept { return data_[i]; }
    const double& operator[](std::size_t i) const noexcept { return data_[i]; }

private:
    double* data_;
    std::size_t size_;
};
