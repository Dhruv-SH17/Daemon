#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <algorithm>

// Never inlined, so that the parameters really have gone by the time the view is read.
[[gnu::noinline]] static auto notionals(std::span<const Trade> trades, std::string_view symbol, int min_size, int n) {
    return large_notionals(trades, symbol, min_size, n);
}

static std::vector<long> collect(auto view) {
    static_assert(std::ranges::view<decltype(view)>, "return a view");
    static_assert(std::is_same_v<std::ranges::range_value_t<decltype(view)>, long>, "the items must be long");
    std::vector<long> out;
    for (long x : view) out.push_back(x);
    return out;
}

SAMPLE("the example") {
    std::vector<Trade> t{{"AAPL", 10, 500}, {"MSFT", 20, 900}, {"AAPL", 11, 5}, {"AAPL", 12, 700}};
    CHECK_EQ(collect(notionals(t, "AAPL", 100, 2)), (std::vector<long>{5000, 8400}));
}

SAMPLE("fewer matches than n") {
    std::vector<Trade> t{{"A", 1, 1}, {"B", 2, 2}, {"A", 3, 3}};
    CHECK_EQ(collect(notionals(t, "A", 1, 10)), (std::vector<long>{1, 9}));
}

TEST("no trades, no matches, and n of 0") {
    std::vector<Trade> none, t{{"A", 1, 1}};
    CHECK_EQ(collect(notionals(none, "A", 1, 3)).size(), 0u);
    CHECK_EQ(collect(notionals(t, "B", 1, 3)).size(), 0u);
    CHECK_EQ(collect(notionals(t, "A", 1, 0)).size(), 0u);
}

TEST("the size limit is included") {
    std::vector<Trade> t{{"A", 1, 99}, {"A", 1, 100}, {"A", 1, 101}};
    CHECK_EQ(collect(notionals(t, "A", 100, 3)), (std::vector<long>{100, 101}));
}

TEST("works in several views at once, without allocating") {
    std::vector<Trade> t{{"A", 2, 10}, {"B", 3, 10}, {"A", 4, 10}, {"B", 5, 10}};
    const auto before = jh::alloc_count();
    auto a = notionals(t, "A", 5, 2);
    auto b = notionals(t, "B", 5, 1);
    long sum_a = 0, sum_b = 0;
    for (long x : a) sum_a += x;
    for (long x : b) sum_b += x;
    const auto after = jh::alloc_count();
    CHECK_EQ(sum_a, 60);
    CHECK_EQ(sum_b, 30);
    CHECK_EQ(after - before, 0u);
}
