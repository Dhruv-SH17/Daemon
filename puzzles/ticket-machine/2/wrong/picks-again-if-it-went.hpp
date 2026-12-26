#pragma once
#include <cstdint>
#include <optional>
#include <random>
#include <unordered_set>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : n_(n), rng_(seed) {}

    std::optional<std::uint64_t> next() {
        if (gone_.size() == n_) return std::nullopt;
        std::uniform_int_distribution<std::uint64_t> pick(0, n_ - 1);
        while (true) {
            const std::uint64_t ticket = pick(rng_);
            if (gone_.insert(ticket).second) return ticket;
        }
    }

private:
    std::uint64_t n_;
    std::unordered_set<std::uint64_t> gone_;
    std::mt19937_64 rng_;
};
