#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <optional>
#include <random>
#include <vector>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t) : left_(n) {
        std::iota(left_.begin(), left_.end(), std::uint64_t{0});
        std::shuffle(left_.begin(), left_.end(), std::mt19937_64{});  // the same order every time
    }

    std::optional<std::uint64_t> next() {
        if (left_.empty()) return std::nullopt;
        const std::uint64_t ticket = left_.back();
        left_.pop_back();
        return ticket;
    }

private:
    std::vector<std::uint64_t> left_;
};
