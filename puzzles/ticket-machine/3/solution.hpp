#pragma once
#include <array>
#include <bit>
#include <cstdint>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) : n_(n) {
        // The fewest bits, in two equal halves, that can hold every ticket.
        const int bits = n > 1 ? std::bit_width(n - 1) : 1;
        half_ = (bits + 1) / 2;
        mask_ = (std::uint64_t{1} << half_) - 1;
        for (std::uint64_t& key : keys_) key = scramble(seed += 0x9e3779b97f4a7c15);
    }

    std::uint64_t ticket(std::uint64_t draw) const {
        do draw = forward(draw); while (draw >= n_);  // off the end of the roll, so go on
        return draw;
    }

    std::uint64_t draw_of(std::uint64_t ticket) const {
        do ticket = backward(ticket); while (ticket >= n_);
        return ticket;
    }

private:
    // Mixes the bits well, so that a small change in x changes about half of them.
    static std::uint64_t scramble(std::uint64_t x) {
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9;
        x = (x ^ (x >> 27)) * 0x94d049bb133111eb;
        return x ^ (x >> 31);
    }

    // Each round can be undone, because `right` is kept as it is.
    std::uint64_t forward(std::uint64_t x) const {
        std::uint64_t left = x >> half_, right = x & mask_;
        for (const std::uint64_t key : keys_) {
            const std::uint64_t mixed = left ^ (scramble(right ^ key) & mask_);
            left = right;
            right = mixed;
        }
        return (left << half_) | right;
    }

    // The same rounds, undone from last to first.
    std::uint64_t backward(std::uint64_t x) const {
        std::uint64_t left = x >> half_, right = x & mask_;
        for (auto key = keys_.rbegin(); key != keys_.rend(); ++key) {
            const std::uint64_t before = right ^ (scramble(left ^ *key) & mask_);
            right = left;
            left = before;
        }
        return (left << half_) | right;
    }

    std::uint64_t n_, mask_;
    int half_;
    std::array<std::uint64_t, 6> keys_;
};
