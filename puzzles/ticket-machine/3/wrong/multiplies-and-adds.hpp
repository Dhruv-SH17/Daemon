#pragma once
#include <cstdint>
#include <numeric>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : n_(n) {
        if (n < 2) return;
        add_ = seed * 0x9e3779b97f4a7c15 % n;
        times_ = (seed * 0xbf58476d1ce4e5b9 + 12345) % n;
        while (std::gcd(times_, n) != 1) ++times_;
        // Finds the number that undoes the multiplication, with Euclid's algorithm.
        __int128 a = times_, b = n, x = 1, y = 0;
        while (b) {
            const __int128 q = a / b, r = a % b, z = x - q * y;
            a = b, b = r, x = y, y = z;
        }
        undo_ = static_cast<std::uint64_t>((x % n + n) % n);
    }

    std::uint64_t ticket(std::uint64_t draw) const {
        return n_ < 2 ? 0 : static_cast<std::uint64_t>((static_cast<unsigned __int128>(draw) * times_ + add_) % n_);
    }

    std::uint64_t draw_of(std::uint64_t ticket) const {
        return n_ < 2 ? 0 : static_cast<std::uint64_t>(static_cast<unsigned __int128>(ticket + n_ - add_) * undo_ % n_);
    }

private:
    std::uint64_t n_, add_ = 0, times_ = 1, undo_ = 1;
};
