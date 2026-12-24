#include "solution.hpp"
#include "harness.hpp"
#include <random>
namespace {
void expect(SpreadNetwork& s, std::size_t a, std::size_t b, std::optional<std::int64_t> want) {
    const auto got = s.spread(a, b);
    const auto text = [](std::optional<std::int64_t> v) { return v ? std::to_string(*v) : std::string("nullopt"); };
    CHECK_MSG(got == want, "spread(" + std::to_string(a) + ", " + std::to_string(b) + "): expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the example") {
    SpreadNetwork s(4);
    CHECK(s.quote(0, 1, 5));
    CHECK(s.quote(1, 2, -2));
    expect(s, 0, 2, 3);
    expect(s, 2, 0, -3);
    CHECK(!s.quote(0, 2, 4));
    expect(s, 0, 2, 3);
    expect(s, 0, 3, std::nullopt);
}

SAMPLE("a contract against itself") {
    SpreadNetwork s(2);
    expect(s, 1, 1, 0);
    CHECK(s.quote(1, 1, 0));
    CHECK(!s.quote(1, 1, 3));
    expect(s, 1, 1, 0);
}

TEST("repeating a quote, either way round, is fine") {
    SpreadNetwork s(2);
    CHECK(s.quote(0, 1, 7));
    CHECK(s.quote(0, 1, 7));
    CHECK(s.quote(1, 0, -7));
    CHECK(!s.quote(1, 0, 7));
}

TEST("joining two large groups through contracts that aren't roots") {
    SpreadNetwork s(8);
    CHECK(s.quote(0, 1, 1));
    CHECK(s.quote(2, 3, 10));
    CHECK(s.quote(1, 3, 100));
    CHECK(s.quote(4, 5, 2));
    CHECK(s.quote(6, 7, 20));
    CHECK(s.quote(5, 7, 200));
    CHECK(s.quote(2, 6, 1000));
    // price(3) = 0 gives 0: 101, 1: 100, 2: 10. Then 6: -990, 7: -1010, 5: -810, 4: -808.
    expect(s, 0, 4, 909);
    expect(s, 7, 1, -1110);
    CHECK(!s.quote(0, 4, 908));
    CHECK(s.quote(4, 0, -909));
}

TEST("random quotes match relabelling every contract") {
    std::mt19937 rng(56);
    for (int round = 0; round < 500; ++round) {
        const std::size_t n = 1 + rng() % 9;
        SpreadNetwork s(n);
        std::vector<std::size_t> group(n);
        std::vector<std::int64_t> price(n, 0);  // relative prices within each group
        for (std::size_t i = 0; i < n; ++i) group[i] = i;
        for (int i = 0; i < 25; ++i) {
            const std::size_t a = rng() % n, b = rng() % n;
            const std::int64_t diff = static_cast<int>(rng() % 7) - 3;
            if (group[a] == group[b]) {
                CHECK_EQ(s.quote(a, b, diff), price[a] - price[b] == diff);
            } else {
                CHECK(s.quote(a, b, diff));
                const std::size_t from = group[b], to = group[a];
                const std::int64_t shift = price[a] - diff - price[b];
                for (std::size_t j = 0; j < n; ++j) if (group[j] == from) group[j] = to, price[j] += shift;
            }
            const std::size_t x = rng() % n, y = rng() % n;
            expect(s, x, y, group[x] == group[y] ? std::optional(price[x] - price[y]) : std::nullopt);
        }
    }
}

TEST("200,000 contracts in a chain, built from each end") {
    constexpr std::size_t n = 200'000;
    constexpr std::int64_t d = 1'000'000'000;
    SpreadNetwork up(n), down(n);
    for (std::size_t i = 1; i < n; ++i) {
        CHECK(up.quote(i, i - 1, d));
        CHECK(up.spread(0, i) == -d * static_cast<std::int64_t>(i));
        CHECK(down.quote(n - i - 1, n - i, d));
        CHECK(down.spread(n - 1, n - i - 1) == -d * static_cast<std::int64_t>(i));
    }
}

TEST("each new contract is quoted against the oldest") {
    constexpr std::size_t n = 200'000;
    SpreadNetwork a(n), b(n);
    for (std::size_t i = 1; i < n; ++i) {
        CHECK(a.quote(0, i, 1));
        CHECK(b.quote(i, 0, 1));
        CHECK(a.spread(i, 0) == -1);
        CHECK(b.spread(0, i) == -1);
    }
}
