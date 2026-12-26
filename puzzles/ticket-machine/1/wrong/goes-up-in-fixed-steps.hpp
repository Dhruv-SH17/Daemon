#pragma once
#include <cstdint>
#include <numeric>
#include <optional>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : n_(n) {
        if (n == 0) return;
        ticket_ = seed % n;
        step_ = (seed * 0x9e3779b97f4a7c15 + 12345) % n;
        while (std::gcd(step_, n) != 1) ++step_;  // so that it visits every ticket
    }

    std::optional<std::uint64_t> next() {
        if (drawn_ == n_) return std::nullopt;
        ++drawn_;
        return ticket_ = (ticket_ + step_) % n_;
    }

private:
    std::uint64_t n_, drawn_ = 0, ticket_ = 0, step_ = 0;
};
