#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <stdexcept>
#include <vector>

class RollingMedian {
public:
    explicit RollingMedian(std::size_t window) : window_(window) {
        if (window == 0) throw std::invalid_argument("the window must hold at least one price");
    }
    void add(std::int64_t price) {
        if (arrivals_.size() == window_) {
            sorted_.erase(std::lower_bound(sorted_.begin(), sorted_.end(), arrivals_.front()));
            arrivals_.pop_front();
        }
        arrivals_.push_back(price);
        sorted_.insert(std::lower_bound(sorted_.begin(), sorted_.end(), price), price);  // O(window)
    }
    std::size_t size() const { return sorted_.size(); }
    double median() const {
        if (sorted_.empty()) throw std::logic_error("no prices yet");
        const std::size_t n = sorted_.size();
        return static_cast<double>(sorted_[(n - 1) / 2] + sorted_[n / 2]) / 2;
    }

private:
    std::size_t window_;
    std::deque<std::int64_t> arrivals_;
    std::vector<std::int64_t> sorted_;
};
