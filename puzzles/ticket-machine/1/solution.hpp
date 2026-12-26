#pragma once
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <random>
#include <vector>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : left_(n), rng_(seed) {
        std::iota(left_.begin(), left_.end(), std::uint64_t{0});
    }

    std::optional<std::uint64_t> next() {
        if (left_.empty()) return std::nullopt;
        std::uniform_int_distribution<std::size_t> pick(0, left_.size() - 1);
        std::uint64_t& place = left_[pick(rng_)];
        const std::uint64_t ticket = place;
        place = left_.back();  // the last ticket fills the gap
        left_.pop_back();
        return ticket;
    }

private:
    std::vector<std::uint64_t> left_;
    std::mt19937_64 rng_;
};
