#pragma once
#include <cstdint>
#include <optional>
#include <vector>

struct Trade { std::int64_t time; std::int64_t price; };
struct Quote { std::int64_t time; std::int64_t bid, ask; };

struct Joined {
    Trade trade;
    std::optional<Quote> quote;
};

inline std::vector<Joined> asof_join(const std::vector<Trade>& trades, const std::vector<Quote>& quotes) {
    (void)trades, (void)quotes;  // TODO
    return {};
}
