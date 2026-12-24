#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

// ---- pricer.hpp ----
class Pricer {
public:
    explicit Pricer(std::string model);
    ~Pricer();
    Pricer(const Pricer& other);
    Pricer(Pricer&& other) noexcept;
    Pricer& operator=(const Pricer& other);
    Pricer& operator=(Pricer&& other) noexcept;

    void add_quote(double price);
    double average() const;
    const std::string& model() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ---- pricer.cpp ----
struct Pricer::Impl {
    std::string model;
    std::vector<double> quotes;
};

inline Pricer::Pricer(std::string model) : impl_(std::make_unique<Impl>(Impl{std::move(model), {}})) {}

// Defaulted here, where Impl is complete and unique_ptr can delete it.
inline Pricer::~Pricer() = default;
inline Pricer::Pricer(Pricer&& other) noexcept : impl_(std::make_unique<Impl>(std::move(*other.impl_))) {}
inline Pricer& Pricer::operator=(Pricer&&) noexcept = default;

inline Pricer::Pricer(const Pricer& other)
    : impl_(other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr) {}

inline Pricer& Pricer::operator=(const Pricer& other) {
    Pricer copy(other);
    impl_.swap(copy.impl_);
    return *this;
}

inline void Pricer::add_quote(double price) { impl_->quotes.push_back(price); }

inline double Pricer::average() const {
    if (impl_->quotes.empty()) return 0;
    double total = 0;
    for (double q : impl_->quotes) total += q;
    return total / static_cast<double>(impl_->quotes.size());
}

inline const std::string& Pricer::model() const { return impl_->model; }
