#pragma once
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

// Rounds each client to the nearest share, so the total can be too high or too low.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights) : weights_(std::move(weights)) {}
    std::vector<std::int64_t> split(std::int64_t shares) {
        const std::int64_t total = std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0});
        std::vector<std::int64_t> given;
        for (const std::int64_t w : weights_) given.push_back((2 * shares * w + total) / (2 * total));
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
};
