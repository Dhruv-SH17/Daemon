#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

// Splits the running total by largest remainder and returns the change, which can be negative.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights)
        : weights_(std::move(weights)), total_weight_(std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0})), had_(weights_.size()) {}

    std::vector<std::int64_t> split(std::int64_t shares) {
        filled_ += shares;
        std::vector<std::int64_t> totals(weights_.size());
        std::int64_t left = filled_;
        for (std::size_t i = 0; i < weights_.size(); ++i) left -= totals[i] = filled_ * weights_[i] / total_weight_;
        std::vector<std::size_t> order(weights_.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return filled_ * weights_[a] % total_weight_ > filled_ * weights_[b] % total_weight_;
        });
        for (std::size_t i = 0; left > 0; ++i, --left) ++totals[order[i]];
        std::vector<std::int64_t> given(weights_.size());
        for (std::size_t i = 0; i < weights_.size(); ++i) given[i] = totals[i] - had_[i];
        had_ = totals;
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
    std::int64_t total_weight_;
    std::vector<std::int64_t> had_;
    std::int64_t filled_ = 0;
};
