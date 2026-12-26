#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights)
        : weights_(std::move(weights)), total_weight_(std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0})) {}

    std::vector<std::int64_t> split(std::int64_t shares) {
        std::vector<std::int64_t> given(weights_.size());
        std::int64_t left = shares;
        for (std::size_t i = 0; i < weights_.size(); ++i) {
            given[i] = shares * weights_[i] / total_weight_;
            left -= given[i];
        }
        // Fewer are left than there are clients. They go to those who lost the most by rounding down.
        std::vector<std::size_t> order(weights_.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return shares * weights_[a] % total_weight_ > shares * weights_[b] % total_weight_;
        });
        for (std::size_t i = 0; left > 0; ++i, --left) ++given[order[i]];
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
    std::int64_t total_weight_;
};
