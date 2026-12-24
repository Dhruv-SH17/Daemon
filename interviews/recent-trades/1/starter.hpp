#pragma once
#include <cstdint>
#include <optional>

class RecentTrades {
public:
    explicit RecentTrades(std::int64_t window) { (void)window; }  // TODO

    void add(std::int64_t time, std::int64_t price, std::int64_t quantity) {
        (void)time, (void)price, (void)quantity;  // TODO
    }

    // The average price over the trades in the window, weighted by quantity.
    std::optional<double> vwap(std::int64_t now) {
        (void)now;
        return std::nullopt;  // TODO
    }
};
