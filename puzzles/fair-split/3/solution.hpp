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
        // In a whole round, everyone's ideal grows by exactly their weight. Giving them that changes nothing else.
        const std::int64_t rounds = shares / total_weight_;
        std::vector<std::int64_t> given(weights_.size());
        for (std::size_t i = 0; i < weights_.size(); ++i) given[i] = rounds * weights_[i];

        for (std::int64_t left = shares % total_weight_; left > 0; --left) {
            const std::size_t i = next();
            ++had_[i], ++given[i];
        }
        return given;
    }

private:
    // Who gets the next share: of the clients who are behind, the one whose next share is due first.
    std::size_t next() {
        if (filled_ == total_weight_) {  // a round is complete, so take it off to keep the numbers small
            filled_ = 0;
            for (std::size_t i = 0; i < weights_.size(); ++i) had_[i] -= weights_[i];
        }
        ++filled_;
        std::size_t best = weights_.size();
        for (std::size_t i = 0; i < weights_.size(); ++i) {
            if (had_[i] * total_weight_ >= filled_ * weights_[i]) continue;  // not behind
            if (best == weights_.size() || (had_[i] + 1) * weights_[best] < (had_[best] + 1) * weights_[i]) best = i;
        }
        return best;  // someone is always behind, because the ideals add up to one more than what's been given
    }

    std::vector<std::int64_t> weights_;
    std::int64_t total_weight_;
    std::vector<std::int64_t> had_;  // each client's total, without the whole rounds
    std::int64_t filled_ = 0;
};
