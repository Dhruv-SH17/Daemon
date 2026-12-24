#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <iterator>
#include <set>
#include <stdexcept>

class RollingMedian {
public:
    explicit RollingMedian(std::size_t window) : window_(window) {
        if (window == 0) throw std::invalid_argument("the window must hold at least one price");
    }

    void add(std::int64_t price) {
        if (arrivals_.size() == window_) {
            remove(arrivals_.front());
            arrivals_.pop_front();
        }
        arrivals_.push_back(price);
        (low_.empty() || price <= *low_.rbegin() ? low_ : high_).insert(price);
        rebalance();
    }

    std::size_t size() const { return arrivals_.size(); }

    double median() const {
        if (arrivals_.empty()) throw std::logic_error("no prices yet");
        if (low_.size() > high_.size()) return static_cast<double>(*low_.rbegin());
        return static_cast<double>((*low_.rbegin() + *high_.begin()) / 2);
    }

private:
    void remove(std::int64_t price) {
        // Anything at or below the top of low_ has a copy there. Erase through an iterator: erase(price) removes every copy.
        if (price <= *low_.rbegin()) low_.erase(low_.find(price));
        else high_.erase(high_.find(price));
        rebalance();
    }

    // Restores low_.size() == high_.size(), or one more. It's never off by more than one move.
    void rebalance() {
        if (low_.size() > high_.size() + 1) high_.insert(low_.extract(std::prev(low_.end())));
        else if (low_.size() < high_.size()) low_.insert(high_.extract(high_.begin()));
    }

    std::size_t window_;
    std::deque<std::int64_t> arrivals_;      // oldest first
    std::multiset<std::int64_t> low_, high_;  // every value in low_ <= every value in high_
};
