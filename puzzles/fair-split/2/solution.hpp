#pragma once
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights)
        : weights_(std::move(weights)), total_weight_(std::accumulate(weights_.begin(), weights_.end(), std::int64_t{0})), had_(weights_.size()) {}

    std::vector<std::int64_t> split(std::int64_t shares) {
        std::vector<std::int64_t> given(weights_.size());
        for (; shares > 0; --shares) {
            const std::size_t i = next();
            ++had_[i], ++given[i];
        }
        return given;
    }

private:
    // Who gets the next share: of the clients who are behind, the one whose next share is due first.
    std::size_t next() {
        ++filled_;
        std::size_t best = weights_.size();
        for (std::size_t i = 0; i < weights_.size(); ++i) {
            if (had_[i] * total_weight_ >= filled_ * weights_[i]) continue;  // not behind
            // A client's share number k is due once the ideal reaches k, which is in proportion to k / weight.
            if (best == weights_.size() || (had_[i] + 1) * weights_[best] < (had_[best] + 1) * weights_[i]) best = i;
        }
        return best;  // someone is always behind, because the ideals add up to one more than what's been given
    }

    std::vector<std::int64_t> weights_;
    std::int64_t total_weight_;
    std::vector<std::int64_t> had_;  // each client's total
    std::int64_t filled_ = 0;
};
