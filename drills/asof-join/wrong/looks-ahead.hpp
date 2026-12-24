#pragma once
#include <cstddef>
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
    std::vector<Joined> out;
    out.reserve(trades.size());
    std::size_t next = 0;  // the first quote later than the current trade
    for (const Trade& t : trades) {
        while (next < quotes.size() && quotes[next].time <= t.time) ++next;
        out.push_back({t, next < quotes.size() ? std::optional(quotes[next]) : std::nullopt});
    }
    return out;
}
