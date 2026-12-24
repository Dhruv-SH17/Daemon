#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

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
    void apply(const Fill& fill) {
        const std::int64_t bought = fill.side == Side::Buy ? fill.quantity : -fill.quantity;
        Holding& h = by_symbol_[fill.symbol];
        h.position += fill.quantity;
        h.cash -= bought * fill.price;
    }

    std::int64_t position(std::string_view symbol) const { return find(symbol).position; }

    std::int64_t pnl(std::string_view symbol, std::int64_t mark) const {
        const Holding h = find(symbol);
        return h.cash + h.position * mark;
    }

private:
    struct Holding {
        std::int64_t position = 0;
        std::int64_t cash = 0;  // what selling brought in, minus what buying cost
    };

    Holding find(std::string_view symbol) const {
        const auto it = by_symbol_.find(symbol);
        return it == by_symbol_.end() ? Holding{} : it->second;
    }

    // Lets a string_view be looked up without making a string.
    struct Hash {
        using is_transparent = void;
        std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
    };
    std::unordered_map<std::string, Holding, Hash, std::equal_to<>> by_symbol_;
};
