#pragma once
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

// Splits each fill by itself, and passes the leftovers round in turn. Small clients then get as many as large ones.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights) : weights_(std::move(weights)) {}
    std::vector<std::int64_t> split(std::int64_t shares) {
        const std::int64_t total = std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0});
        std::vector<std::int64_t> given;
        std::int64_t left = shares;
        for (const std::int64_t w : weights_) given.push_back(shares * w / total), left -= given.back();
        for (; left > 0; --left) ++given[turn_], turn_ = (turn_ + 1) % given.size();
        return given;
    }

private:
    std::vector<std::int64_t> weights_;
    std::size_t turn_ = 0;
};
