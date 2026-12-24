#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

class LargestTrades {
public:
    explicit LargestTrades(std::size_t k) : k_(k) {}

    void add(std::int64_t value) {
        if (heap_.size() < k_) {
            heap_.push_back(value);
            std::push_heap(heap_.begin(), heap_.end(), std::less<>{});
        } else if (k_ > 0 && value > *std::min_element(heap_.begin(), heap_.end())) {
            std::pop_heap(heap_.begin(), heap_.end(), std::less<>{});  // BUG: evicts the largest
            heap_.back() = value;
            std::push_heap(heap_.begin(), heap_.end(), std::less<>{});
        }
    }

    std::vector<std::int64_t> top() const {
        auto v = heap_;
        std::sort(v.begin(), v.end(), std::greater<>{});
        return v;
    }

private:
    std::size_t k_;
    std::vector<std::int64_t> heap_;  // a min-heap: front() is the smallest of the k largest
};
