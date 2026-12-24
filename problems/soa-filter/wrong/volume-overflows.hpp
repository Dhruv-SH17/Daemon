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

inline TradeColumns to_columns(std::span<const Trade> trades) {
    TradeColumns c;
    c.price.reserve(trades.size());
    c.qty.reserve(trades.size());
    for (const Trade& t : trades) {
        c.price.push_back(t.price);
        c.qty.push_back(t.qty);
    }
    return c;
}

inline Totals aggregate(const TradeColumns& c, std::int64_t lo, std::int64_t hi) {
    Totals t;
    std::int32_t volume = 0;
    const std::size_t n = c.price.size();
    const std::int64_t* const price = c.price.data();
    const std::int32_t* const qty = c.qty.data();
    for (std::size_t i = 0; i < n; ++i) {
        const std::int64_t p = price[i];
        const std::int64_t keep = std::int64_t{p >= lo} & std::int64_t{p <= hi};  // 1 or 0
        const std::int64_t q = qty[i] & -keep;                                    // qty or 0
        t.count += keep;
        volume += static_cast<std::int32_t>(q);
        t.notional += p * q;
    }
    t.volume = volume;
    return t;
}
