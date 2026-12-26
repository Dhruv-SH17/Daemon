#pragma once
#include <cstdint>
#include <optional>
#include <random>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : n_(n), rng_(seed) {}

    std::optional<std::uint64_t> next() {
        if (drawn_ == n_) return std::nullopt;
        ++drawn_;
        return rng_() % n_;
    }

private:
    std::uint64_t n_, drawn_ = 0;
    std::mt19937_64 rng_;
};
