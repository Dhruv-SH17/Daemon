#pragma once
#include "types.hpp"
#include <optional>
#include <vector>

struct Limits {
    Qty max_order = 20;                     // lots in one order
    std::int64_t max_notional = 1'000'000;  // price times quantity of one order, ignoring the sign of the price
    std::int64_t max_position = 50;         // in lots, long or short, for each instrument
    std::size_t max_per_second = 1000;      // new orders in any one second
};

template <class Gateway>
class OrderManager {
public:
    OrderManager(Gateway& gateway, std::size_t instruments, Limits limits) : gateway_(gateway), limits_(limits) {
        // TODO
        (void)instruments;
    }

    // What the strategy wants on one side of one instrument.
    void set_target(Instrument i, Side side, Quote target, std::uint64_t now) {
        // TODO
        (void)i, (void)side, (void)target, (void)now;
    }

    // Returns the fill, matched to what you ordered, or nothing if it makes no sense.
    std::optional<Fill> on(const Filled& m, std::uint64_t now) {
        // TODO
        (void)m, (void)now;
        return std::nullopt;
    }
    void on(const Rejected& m, std::uint64_t now) {
        // TODO
        (void)m, (void)now;
    }
    void on(const Cancelled& m, std::uint64_t now) {
        // TODO
        (void)m, (void)now;
    }

    // Cancels everything, and sends no new orders from now on.
    void halt() {
        // TODO
    }

    bool halted() const { return false; }                  // TODO
    std::int64_t position(Instrument) const { return 0; }  // TODO
    std::uint64_t blocked() const { return 0; }            // TODO: new orders stopped by a limit or a halt

private:
    Gateway& gateway_;
    Limits limits_;
    // TODO: the state of each side of each instrument
};
