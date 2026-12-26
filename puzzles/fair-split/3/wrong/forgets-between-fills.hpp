#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

// Whole rounds are right, but the remainder is split by itself, without looking at what came before.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights)
        : weights_(std::move(weights)), total_weight_(std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0})) {}

    std::vector<std::int64_t> split(std::int64_t shares) {
        const std::int64_t rounds = shares / total_weight_, rest = shares % total_weight_;
        std::vector<std::int64_t> given(weights_.size());
        std::int64_t left = rest;
        for (std::size_t i = 0; i < weights_.size(); ++i) {
            const std::int64_t part = rest * weights_[i] / total_weight_;
            given[i] = rounds * weights_[i] + part;
            left -= part;
        }
        std::vector<std::size_t> order(weights_.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return rest * weights_[a] % total_weight_ > rest * weights_[b] % total_weight_;
        });
        for (std::size_t i = 0; left > 0; ++i, --left) ++given[order[i]];
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
    std::int64_t total_weight_;
};
