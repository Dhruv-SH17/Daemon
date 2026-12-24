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
        if (prices_.size() == window_) prices_.pop_front();
        prices_.push_back(price);
    }
    std::size_t size() const { return prices_.size(); }
    double median() const {
        if (prices_.empty()) throw std::logic_error("no prices yet");
        std::vector<std::int64_t> v(prices_.begin(), prices_.end());
        const auto mid = v.begin() + static_cast<std::ptrdiff_t>(v.size() / 2);
        std::nth_element(v.begin(), mid, v.end());
        if (v.size() % 2) return static_cast<double>(*mid);
        return static_cast<double>(*mid + *std::max_element(v.begin(), mid)) / 2;
    }

private:
    std::size_t window_;
    std::deque<std::int64_t> prices_;
};
