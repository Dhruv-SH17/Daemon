#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <random>
#include <vector>

namespace {
Trade make(std::int64_t price, std::int32_t qty) {
    Trade t{};
    t.price = price;
    t.qty = qty;
    return t;
}

// The baseline: a branch per trade, over the original structs.
__attribute__((noinline)) Totals branchy_aos(const std::vector<Trade>& trades, std::int64_t lo, std::int64_t hi) {
    Totals r;
    for (const Trade& t : trades) {
        if (t.price >= lo && t.price <= hi) {
            r.count += 1;
            r.volume += t.qty;
            r.notional += t.price * t.qty;
        }
    }
    return r;
}

void same(const Totals& got, const Totals& want) {
    CHECK_EQ(got.count, want.count);
    CHECK_EQ(got.volume, want.volume);
    CHECK_EQ(got.notional, want.notional);
}

std::vector<Trade> random_trades(std::size_t n, unsigned seed) {
    std::mt19937_64 rng(seed);
    std::vector<Trade> v(n);
    for (Trade& t : v) t = make(static_cast<std::int64_t>(rng() % 1000), static_cast<std::int32_t>(rng() % 500) + 1);
    return v;
}
}  // namespace

SAMPLE("totals over a price range") {
    const std::vector<Trade> trades{make(100, 5), make(105, 7), make(110, 1), make(120, 9)};
    const TradeColumns c = to_columns(trades);
    same(aggregate(c, 105, 110), {2, 8, 845});
}

SAMPLE("nothing in range") {
    const std::vector<Trade> trades{make(100, 5), make(105, 7)};
    same(aggregate(to_columns(trades), 101, 104), {0, 0, 0});
}

TEST("to_columns copies each price and quantity in order") {
    const auto trades = random_trades(1000, 3);
    const TradeColumns c = to_columns(trades);
    CHECK_EQ(c.price.size(), 1000);
    CHECK_EQ(c.qty.size(), 1000);
    for (std::size_t i = 0; i < 1000; ++i) {
        CHECK_EQ(c.price[i], trades[i].price);
        CHECK_EQ(c.qty[i], trades[i].qty);
    }
}

TEST("no trades") { same(aggregate(to_columns({}), 0, 100), {0, 0, 0}); }

TEST("both ends of the range are included") {
    const std::vector<Trade> trades{make(9, 1), make(10, 10), make(11, 100), make(12, 1000), make(13, 10000)};
    const TradeColumns c = to_columns(trades);
    same(aggregate(c, 10, 12), {3, 1110, 10 * 10 + 11 * 100 + 12 * 1000});
    same(aggregate(c, 11, 11), {1, 100, 1100});
    same(aggregate(c, 12, 10), {0, 0, 0});
}

TEST("negative prices, and the widest possible range") {
    constexpr auto min = std::numeric_limits<std::int64_t>::min(), max = std::numeric_limits<std::int64_t>::max();
    const std::vector<Trade> trades{make(-50, 2), make(0, 3), make(50, 4)};
    const TradeColumns c = to_columns(trades);
    same(aggregate(c, min, max), {3, 9, 100});
    same(aggregate(c, min, -1), {1, 2, -100});
    same(aggregate(c, 1, max), {1, 4, 200});
}

TEST("totals larger than 32 bits, and a full 32-bit quantity") {
    constexpr std::int32_t big = std::numeric_limits<std::int32_t>::max();
    const std::vector<Trade> trades{make(1'000'000, big), make(1'000'001, big), make(5, big)};
    same(aggregate(to_columns(trades), 1'000'000, 2'000'000),
         {2, 2 * std::int64_t{big}, 2'000'001 * std::int64_t{big}});
}

TEST("a rejected trade with an extreme price has no effect") {
    constexpr auto min = std::numeric_limits<std::int64_t>::min(), max = std::numeric_limits<std::int64_t>::max();
    const std::vector<Trade> trades{make(max, 500), make(10, 3), make(min, 500)};
    same(aggregate(to_columns(trades), 0, 100), {1, 3, 30});
}

TEST("random data of every size up to 200") {
    std::mt19937_64 rng(24);
    for (std::size_t n = 0; n <= 200; ++n) {
        const auto trades = random_trades(n, static_cast<unsigned>(n));
        const TradeColumns c = to_columns(trades);
        for (int i = 0; i < 5; ++i) {
            const auto lo = static_cast<std::int64_t>(rng() % 1000), hi = lo + static_cast<std::int64_t>(rng() % 500);
            same(aggregate(c, lo, hi), branchy_aos(trades, lo, hi));
        }
    }
}

PERF_TEST("one million random trades, against a branchy loop over the structs") {
    const auto trades = random_trades(1'000'000, 1);
    const TradeColumns c = to_columns(trades);
    Totals want, got;
    double base = 1e300, mine = 1e300;
    for (int round = 0; round < 15; ++round) {  // take turns, so other load on the machine affects both
        base = std::min(base, jh::best_ns(1, [&] { want = branchy_aos(trades, 250, 749); jh::clobber(); }));
        mine = std::min(mine, jh::best_ns(1, [&] { got = aggregate(c, 250, 749); jh::clobber(); }));
    }
    same(got, want);
    jh::metric("branchy structs", base / 1e6, "ns/trade");
    jh::metric("yours", mine / 1e6, "ns/trade");
    jh::metric("speed-up", base / mine, "x");
    CHECK_MSG(base / mine > 2, "less than 2x as fast as the branchy loop over the structs");
}

PERF_TEST("unpredictable data costs no more than sorted data") {
    auto trades = random_trades(1'000'000, 2);
    const TradeColumns random = to_columns(trades);
    std::sort(trades.begin(), trades.end(), [](const Trade& a, const Trade& b) { return a.price < b.price; });
    const TradeColumns sorted = to_columns(trades);
    Totals a, b;
    double sorted_ns = 1e300, random_ns = 1e300;
    for (int round = 0; round < 15; ++round) {
        sorted_ns = std::min(sorted_ns, jh::best_ns(1, [&] { a = aggregate(sorted, 250, 749); jh::clobber(); }));
        random_ns = std::min(random_ns, jh::best_ns(1, [&] { b = aggregate(random, 250, 749); jh::clobber(); }));
    }
    same(a, b);
    jh::metric("sorted", sorted_ns / 1e6, "ns/trade");
    jh::metric("random", random_ns / 1e6, "ns/trade");
    CHECK_MSG(random_ns < 2 * sorted_ns, "over 2x slower on random data than on sorted data, so the loop still branches on the price");
}
