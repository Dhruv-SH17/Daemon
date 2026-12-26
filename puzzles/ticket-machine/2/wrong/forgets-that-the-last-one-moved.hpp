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
        const auto it = moved_.find(place);
        const std::uint64_t ticket = it == moved_.end() ? place : it->second;
        moved_[place] = last;  // the last place may hold another ticket by now
        left_ = last;
        return ticket;
    }

private:
    std::uint64_t left_;
    std::unordered_map<std::uint64_t, std::uint64_t> moved_;
    std::mt19937_64 rng_;
};
