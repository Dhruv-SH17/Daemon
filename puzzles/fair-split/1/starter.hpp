#pragma once
#include <cstdint>
#include <utility>
#include <vector>

class FairSplit {
public:
    // One weight for each client.
    explicit FairSplit(std::vector<std::int64_t> weights) : weights_(std::move(weights)) {}

    // How many of these shares each client gets, in the order of the weights.
    std::vector<std::int64_t> split(std::int64_t shares) {
        (void)shares;
        return std::vector<std::int64_t>(weights_.size());  // TODO
    }

private:
    std::vector<std::int64_t> weights_;
};
