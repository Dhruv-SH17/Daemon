#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

// ---- pricer.hpp ----
// TODO: hide the private members behind a pointer to Impl
class Pricer {
public:
    explicit Pricer(std::string model) : model_(std::move(model)) {}

    void add_quote(double price) { quotes_.push_back(price); }

    double average() const {
        if (quotes_.empty()) return 0;
        double total = 0;
        for (double q : quotes_) total += q;
        return total / static_cast<double>(quotes_.size());
    }

    const std::string& model() const { return model_; }

private:
    std::string model_;
    std::vector<double> quotes_;
};

// ---- pricer.cpp ----
