#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <algorithm>
#include <random>

SAMPLE("the example") {
    ConflatingQueue q(10);
    std::uint32_t s = 99;
    Quote quote;
    CHECK(!q.pop(s, quote));
    CHECK_EQ(s, 99u);
    q.publish(3, {100, 101});
    q.publish(7, {50, 52});
    q.publish(3, {101, 102});
    CHECK_EQ(q.waiting(), 2);
    CHECK(q.pop(s, quote));
    CHECK_EQ(s, 3u);
    CHECK_EQ(quote.bid, 101);
    CHECK_EQ(quote.ask, 102);
    CHECK(q.pop(s, quote));
    CHECK_EQ(s, 7u);
    CHECK_EQ(quote.bid, 50);
    CHECK(!q.pop(s, quote));
}

SAMPLE("a popped symbol goes to the back when it is published again") {
    ConflatingQueue q(3);
    q.publish(0, {1, 2});
    q.publish(1, {3, 4});
    std::uint32_t s = 0;
    Quote quote;
    CHECK(q.pop(s, quote));
    CHECK_EQ(s, 0u);
    q.publish(0, {5, 6});
    CHECK(q.pop(s, quote));
    CHECK_EQ(s, 1u);
    CHECK(q.pop(s, quote));
    CHECK_EQ(s, 0u);
    CHECK_EQ(quote.bid, 5);
}

TEST("one symbol") {
    ConflatingQueue q(1);
    std::uint32_t s = 5;
    Quote quote;
    for (int i = 0; i < 5; ++i) {
        q.publish(0, {i, i + 1});
        q.publish(0, {i + 10, i + 11});
        CHECK_EQ(q.waiting(), 1);
        CHECK(q.pop(s, quote));
        CHECK_EQ(quote.bid, i + 10);
        CHECK(!q.pop(s, quote));
    }
}

TEST("matches a reference on random operations, without allocating") {
    constexpr std::uint32_t N = 12;
    ConflatingQueue q(N);
    std::vector<std::uint32_t> order;
    std::int64_t latest[N] = {};
    std::mt19937 rng(7);
    for (int i = 0; i < 50'000; ++i) {
        const bool pub = rng() % 100 < 55;
        const auto sym = static_cast<std::uint32_t>(rng() % N);
        std::uint32_t s = 0;
        Quote quote;
        bool got = false;
        const auto before = jh::alloc_count();
        if (pub) q.publish(sym, {i, i + 1}); else got = q.pop(s, quote);
        CHECK_EQ(jh::alloc_count() - before, 0);
        if (pub) {
            latest[sym] = i;
            if (std::find(order.begin(), order.end(), sym) == order.end()) order.push_back(sym);
        } else {
            CHECK_EQ(got, !order.empty());
            if (got) {
                CHECK_EQ(s, order.front());
                CHECK_EQ(quote.bid, latest[s]);
                order.erase(order.begin());
            }
        }
        CHECK_EQ(q.waiting(), order.size());
    }
}
