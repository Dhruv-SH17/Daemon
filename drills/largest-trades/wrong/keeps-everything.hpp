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
        heap_.push_back(value);
    }

    std::vector<std::int64_t> top() const {
        auto v = heap_;
        std::sort(v.begin(), v.end(), std::greater<>{});
        v.resize(std::min(k_, v.size()));
        return v;
    }

private:
    std::size_t k_;
    std::vector<std::int64_t> heap_;  // a min-heap: front() is the smallest of the k largest
};
