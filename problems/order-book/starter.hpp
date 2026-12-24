#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

enum class Side { buy, sell };

struct Level {
    std::int64_t price;
    std::uint64_t qty;     // total quantity at this price
    std::uint32_t orders;  // number of orders at this price
};

class OrderBook {
public:
    // Joins the back of its level. False if qty is 0 or the id is in use.
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty) {
        // TODO
        (void)id;
        (void)side;
        (void)price;
        (void)qty;
        return false;
    }

    bool cancel(std::uint64_t id) {
        // TODO
        (void)id;
        return false;
    }

    // Keeps the order's place. Removes the order if `by` is at least what's left.
    bool reduce(std::uint64_t id, std::uint32_t by) {
        // TODO
        (void)id;
        (void)by;
        return false;
    }

    // Keeps the order's place only if the price is unchanged and qty doesn't go up.
    bool modify(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
        // TODO
        (void)id;
        (void)price;
        (void)qty;
        return false;
    }

    std::optional<Level> best_bid() const { return std::nullopt; }  // TODO
    std::optional<Level> best_ask() const { return std::nullopt; }  // TODO

    // Writes levels best first. Returns how many were written.
    std::size_t depth(Side side, std::span<Level> out) const {
        // TODO
        (void)side;
        (void)out;
        return 0;
    }

    // The oldest order at the best price.
    std::optional<std::uint64_t> front(Side side) const {
        // TODO
        (void)side;
        return std::nullopt;
    }

    std::size_t size() const { return 0; }  // TODO
};
