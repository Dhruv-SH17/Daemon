#pragma once
#include "types.hpp"
#include <cstddef>
#include <cstdint>

struct QuoteParams {
    double half_spread = 1.5;        // ticks from the centre to each quote
    double skew_per_lot = 0.02;      // ticks to move the centre for each lot held
    Qty size = 10;                   // the usual quantity on each side
    std::int64_t max_position = 50;  // in lots, long or short
    Price tolerance = 1;             // keep an old price that's within this many ticks of the new one
};

class Strategy {
public:
    Strategy(std::size_t instruments, QuoteParams params) {
        // TODO
        (void)instruments, (void)params;
    }

    // The quotes you want now. `valid` says whether the book can be trusted.
    Quotes quote(Instrument i, const Bbo& best, bool valid) {
        // TODO
        (void)i, (void)best, (void)valid;
        return {};
    }

    void on_fill(Instrument i, Side side, Price price, Qty qty) {
        // TODO
        (void)i, (void)side, (void)price, (void)qty;
    }

    std::int64_t position(Instrument i) const {
        // TODO
        (void)i;
        return 0;
    }

    double pnl(Instrument i, double mark) const {
        // TODO
        (void)i, (void)mark;
        return 0;
    }

private:
    // TODO: what to remember for each instrument
};
