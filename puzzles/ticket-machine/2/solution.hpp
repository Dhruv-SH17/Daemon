#pragma once
#include <cstdint>
#include <optional>
#include <random>
#include <unordered_map>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : left_(n), rng_(seed) {}

    std::optional<std::uint64_t> next() {
        if (left_ == 0) return std::nullopt;
        std::uniform_int_distribution<std::uint64_t> pick(0, left_ - 1);
        const std::uint64_t place = pick(rng_), last = left_ - 1;
        const std::uint64_t ticket = at(place);
        if (place != last) moved_[place] = at(last);  // the last ticket fills the gap
        moved_.erase(last);
        left_ = last;
        return ticket;
    }

private:
    // The ticket in this place. Place i holds ticket i, unless another was moved there.
    std::uint64_t at(std::uint64_t place) const {
        const auto it = moved_.find(place);
        return it == moved_.end() ? place : it->second;
    }

    std::uint64_t left_;  // places 0 to left_ - 1 still hold a ticket
    std::unordered_map<std::uint64_t, std::uint64_t> moved_;
    std::mt19937_64 rng_;
};
