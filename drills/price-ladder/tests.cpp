#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

SAMPLE("a buy ladder") {
    PriceLadder bids(Side::buy);
    CHECK(!bids.best());
    bids.set(100, 5);
    bids.set(102, 7);
    bids.set(101, 9);
    CHECK(bids.best().has_value());
    CHECK_EQ(bids.best()->price, 102);
    CHECK_EQ(bids.best()->qty, 7);
    CHECK_EQ(bids.available(101), 16);
    bids.set(102, 0);
    CHECK_EQ(bids.best()->price, 101);
    CHECK_EQ(bids.size(), 2);
}

SAMPLE("a sell ladder") {
    PriceLadder asks(Side::sell);
    asks.set(105, 1);
    asks.set(103, 2);
    asks.set(104, 4);
    CHECK_EQ(asks.best()->price, 103);
    CHECK_EQ(asks.at(1).price, 104);
    CHECK_EQ(asks.at(2).price, 105);
    CHECK_EQ(asks.available(104), 6);
    CHECK_EQ(asks.available(102), 0);
}

TEST("removing a level that isn't there does nothing") {
    PriceLadder p(Side::buy);
    p.set(5, 0);
    CHECK_EQ(p.size(), 0);
    p.set(10, 1);
    p.set(5, 0);
    p.set(15, 0);
    CHECK_EQ(p.size(), 1);
    CHECK_EQ(p.best()->price, 10);
}

TEST("set replaces a quantity, and doesn't add to it") {
    PriceLadder p(Side::sell);
    p.set(-3, 10);
    p.set(-3, 4);
    CHECK_EQ(p.size(), 1);
    CHECK_EQ(p.best()->qty, 4);
}

template <class Order> static void compare(Side side, unsigned seed) {
    PriceLadder p(side);
    std::map<std::int64_t, std::uint64_t, Order> ref;  // best first
    std::mt19937 rng(seed);
    for (int i = 0; i < 20'000; ++i) {
        const std::int64_t price = static_cast<std::int64_t>(rng() % 61) - 30;
        const std::uint64_t qty = rng() % 3 == 0 ? 0 : rng() % 1000;
        p.set(price, qty);
        if (qty) ref[price] = qty; else ref.erase(price);
        CHECK_EQ(p.size(), ref.size());
        std::size_t at = 0;
        std::uint64_t total = 0;
        const std::int64_t limit = static_cast<std::int64_t>(rng() % 61) - 30;
        for (const auto& [px, q] : ref) {
            CHECK_EQ(p.at(at).price, px);
            CHECK_EQ(p.at(at).qty, q);
            if (!Order{}(limit, px)) total += q;
            ++at;
        }
        CHECK_EQ(p.available(limit), total);
    }
}

TEST("matches a map on random updates, both sides") {
    compare<std::greater<std::int64_t>>(Side::buy, 1);
    compare<std::less<std::int64_t>>(Side::sell, 2);
}
