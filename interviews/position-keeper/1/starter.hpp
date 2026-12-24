#pragma once
#include <cstdint>
#include <string>
#include <string_view>

enum class Side { Buy, Sell };

struct Fill {
    std::uint64_t id;
    std::string symbol;
    Side side;
    std::int64_t quantity;  // more than 0
    std::int64_t price;     // in ticks
};

class Positions {
public:
    void apply(const Fill& fill) { (void)fill; }  // TODO

    // Bought minus sold.
    std::int64_t position(std::string_view symbol) const {
        (void)symbol;
        return 0;  // TODO
    }

    // Total profit or loss in ticks, with the position closed at `mark`.
    std::int64_t pnl(std::string_view symbol, std::int64_t mark) const {
        (void)symbol, (void)mark;
        return 0;  // TODO
    }
};
