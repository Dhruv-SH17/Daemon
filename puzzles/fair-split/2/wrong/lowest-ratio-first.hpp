#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Always serves the lowest total / weight, so a large client waits while every small one gets a first share.
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights) : weights_(std::move(weights)), had_(weights_.size()) {}
    std::vector<std::int64_t> split(std::int64_t shares) {
        std::vector<std::int64_t> given(weights_.size());
        for (; shares > 0; --shares) {
            std::size_t best = 0;
            for (std::size_t i = 1; i < weights_.size(); ++i)
                if (had_[i] * weights_[best] < had_[best] * weights_[i]) best = i;
            ++had_[best], ++given[best];
        }
        return given;
    }

private:
    std::vector<std::int64_t> weights_, had_;
};
