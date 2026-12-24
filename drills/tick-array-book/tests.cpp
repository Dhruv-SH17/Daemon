#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <map>
#include <random>

SAMPLE("the example") {
    TickArrayBook book(1000, 100);
    CHECK(!book.best(Side::buy));
    CHECK(book.add(Side::buy, 1050, 10));
    CHECK(book.add(Side::buy, 1047, 5));
    CHECK(book.best(Side::buy) == 1050);
    CHECK(book.remove(Side::buy, 1050, 10));
    CHECK(book.best(Side::buy) == 1047);
    CHECK(!book.add(Side::buy, 1100, 1));
}

SAMPLE("the sell side") {
    TickArrayBook book(-10, 20);
    CHECK(!book.best(Side::sell));
    CHECK(book.add(Side::sell, 3, 7));
    CHECK(book.add(Side::sell, -2, 4));
    CHECK(book.best(Side::sell) == -2);
    CHECK(book.remove(Side::sell, -2, 1));
    CHECK(book.best(Side::sell) == -2);
    CHECK_EQ(book.qty_at(Side::sell, -2), 3);
    CHECK(book.remove(Side::sell, -2, 3));
    CHECK(book.best(Side::sell) == 3);
    CHECK(book.remove(Side::sell, 3, 7));
    CHECK(!book.best(Side::sell));
}

TEST("the edges of the range") {
    TickArrayBook b(-5, 10);  // -5 to 4
    CHECK(!b.add(Side::buy, -6, 1));
    CHECK(!b.add(Side::sell, 5, 1));
    CHECK(b.add(Side::buy, -5, 1));
    CHECK(b.add(Side::sell, 4, 1));
    CHECK(b.best(Side::buy) == -5);
    CHECK(b.best(Side::sell) == 4);
    CHECK_EQ(b.qty_at(Side::buy, 5), 0);
    CHECK_EQ(b.qty_at(Side::buy, INT64_MAX / 2), 0);
    CHECK(b.remove(Side::buy, -5, 1));
    CHECK(b.remove(Side::sell, 4, 1));
    CHECK(!b.best(Side::buy));
    CHECK(!b.best(Side::sell));
}

TEST("invalid removals change nothing") {
    TickArrayBook b(0, 10);
    b.add(Side::buy, 5, 3);
    CHECK(!b.remove(Side::buy, 5, 4));
    CHECK(!b.remove(Side::buy, 5, 0));
    CHECK(!b.remove(Side::buy, 6, 1));
    CHECK(!b.remove(Side::sell, 5, 1));
    CHECK(!b.remove(Side::buy, 10, 1));
    CHECK(!b.add(Side::buy, 5, 0));
    CHECK_EQ(b.qty_at(Side::buy, 5), 3);
    CHECK(b.best(Side::buy) == 5);
}

TEST("matches maps on random operations, without allocating") {
    TickArrayBook b(-20, 41);
    std::map<std::int64_t, std::uint64_t> ref[2];
    std::mt19937 rng(12);
    for (int i = 0; i < 50'000; ++i) {
        const Side s = rng() % 2 ? Side::buy : Side::sell;
        auto& r = ref[s == Side::buy ? 0 : 1];
        const std::int64_t p = static_cast<std::int64_t>(rng() % 45) - 22;
        const std::uint64_t q = rng() % 6;
        const bool add = rng() % 2;
        const auto before = jh::alloc_count();
        const bool got = add ? b.add(s, p, q) : b.remove(s, p, q);
        CHECK_EQ(jh::alloc_count() - before, 0);
        bool want = q > 0 && p >= -20 && p <= 20;
        if (add) { if (want) r[p] += q; }
        else {
            const auto it = r.find(p);
            want = want && it != r.end() && it->second >= q;
            if (want && (it->second -= q) == 0) r.erase(it);
        }
        CHECK_EQ(got, want);
        const auto best = b.best(s);
        CHECK_EQ(best.has_value(), !r.empty());
        if (best) CHECK_EQ(*best, s == Side::buy ? r.rbegin()->first : r.begin()->first);
        CHECK_EQ(b.qty_at(s, p), r.count(p) ? r[p] : 0);
    }
}
