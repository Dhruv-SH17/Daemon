#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

struct Trade {
    std::int64_t ts;
    std::int64_t price;
    std::int32_t qty;
    std::uint32_t instrument;
    std::uint64_t order_id;
    std::uint64_t match_id;
    char account[24];
};
static_assert(sizeof(Trade) == 64);

struct TradeColumns {
    std::vector<std::int64_t> price;
    std::vector<std::int32_t> qty;
};

struct Totals {
    std::int64_t count = 0;
    std::int64_t volume = 0;
    std::int64_t notional = 0;
};

// Copies the price and quantity of each trade, in order.
inline TradeColumns to_columns(std::span<const Trade> trades) {
    // TODO
    (void)trades;
    return {};
}

// Totals over the trades with lo <= price <= hi.
inline Totals aggregate(const TradeColumns& c, std::int64_t lo, std::int64_t hi) {
    // TODO
    (void)c;
    (void)lo;
    (void)hi;
    return {};
}
