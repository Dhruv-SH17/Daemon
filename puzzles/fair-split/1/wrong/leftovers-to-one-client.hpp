#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

// Rounds down, then gives everything that's left to the largest client.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights) : weights_(std::move(weights)) {}
    std::vector<std::int64_t> split(std::int64_t shares) {
        const std::int64_t total = std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0});
        std::vector<std::int64_t> given;
        std::int64_t left = shares;
        for (const std::int64_t w : weights_) given.push_back(shares * w / total), left -= given.back();
        given[static_cast<std::size_t>(std::max_element(weights_.begin(), weights_.end()) - weights_.begin())] += left;
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
};
