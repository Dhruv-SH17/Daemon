#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
using V = std::vector<std::int64_t>;
namespace {
void expect(const V& ts, std::int64_t from, std::int64_t to, std::size_t first, std::size_t last) {
    const auto got = time_range(ts, from, to);
    CHECK_EQ(got.first, first);
    CHECK_EQ(got.second, last);
}
}  // namespace

SAMPLE("the examples") {
    expect({10, 20, 20, 30}, 20, 30, 1, 3);
    expect({10, 20, 20, 30}, 21, 25, 3, 3);
    expect({10, 20, 20, 30}, 31, 99, 4, 4);
}

TEST("edges") {
    expect({}, 1, 2, 0, 0);
    expect({5}, 5, 5, 0, 0);
    expect({5}, 5, 6, 0, 1);
    expect({5, 5, 5}, 0, 5, 0, 0);
    expect({INT64_MIN, 0, INT64_MAX}, INT64_MIN, INT64_MAX, 0, 2);
}

TEST("random logs match the standard library") {
    std::mt19937 rng(9);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 15);
        for (auto& x : v) x = static_cast<int>(rng() % 12);
        std::sort(v.begin(), v.end());
        std::int64_t a = static_cast<int>(rng() % 14) - 1, b = static_cast<int>(rng() % 14) - 1;
        if (a > b) std::swap(a, b);
        expect(v, a, b, static_cast<std::size_t>(std::lower_bound(v.begin(), v.end(), a) - v.begin()),
               static_cast<std::size_t>(std::lower_bound(v.begin(), v.end(), b) - v.begin()));
    }
}

TEST("100,000 searches in 1,000,000 timestamps") {
    V v(1'000'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int64_t>(i / 2);  // every timestamp twice
    for (std::size_t q = 0; q < 100'000; ++q) {
        const std::size_t a = 400'000 + q % 50'000;
        expect(v, static_cast<std::int64_t>(a), static_cast<std::int64_t>(a + 7), 2 * a, 2 * a + 14);
    }
}
