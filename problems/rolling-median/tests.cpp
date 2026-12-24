#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <vector>
namespace {
void expect_none(const RollingMedian& m) {
    CHECK_EQ(m.size(), 0);
    CHECK_THROWS_AS((void)m.median(), std::logic_error);
}
}  // namespace

SAMPLE("the example") {
    RollingMedian m(3);
    m.add(10);
    CHECK_EQ(m.median(), 10.0);
    m.add(40);
    CHECK_EQ(m.median(), 25.0);
    m.add(20);
    CHECK_EQ(m.median(), 20.0);
    m.add(50);
    CHECK_EQ(m.median(), 40.0);
    CHECK_EQ(m.size(), 3);
}

SAMPLE("an average that ends in .5") {
    RollingMedian m(2);
    m.add(1);
    m.add(2);
    CHECK_EQ(m.median(), 1.5);
    m.add(-3);
    CHECK_EQ(m.median(), -0.5);
}

SAMPLE("bad arguments and an empty window") {
    CHECK_THROWS_AS(RollingMedian(0), std::invalid_argument);
    expect_none(RollingMedian(5));
}

TEST("a window of one is the latest price") {
    RollingMedian m(1);
    for (int i = 0; i < 100; ++i) {
        m.add(i * 37 % 11);
        CHECK_EQ(m.median(), i * 37 % 11);
        CHECK_EQ(m.size(), 1);
    }
}

TEST("repeated prices leave one at a time") {
    RollingMedian m(5);
    for (int p : {7, 7, 7, 1, 9}) m.add(p);
    CHECK_EQ(m.median(), 7.0);
    m.add(9);
    CHECK_EQ(m.size(), 5);
    CHECK_EQ(m.median(), 7.0);
    m.add(9);
    CHECK_EQ(m.median(), 9.0);
}

TEST("large prices") {
    RollingMedian m(4);
    constexpr std::int64_t big = 1'000'000'000'000'000;
    m.add(big), m.add(big - 1);
    CHECK_EQ(m.median(), 999'999'999'999'999.5);
    m.add(-big), m.add(-big);
    CHECK_EQ(m.median(), -0.5);
}

TEST("random prices match sorting the window") {
    std::mt19937 rng(52);
    for (std::size_t window : {1, 2, 3, 4, 7, 20, 1000}) {
        for (int range : {4, 1000}) {
            RollingMedian m(window);
            std::vector<std::int64_t> all;
            for (int i = 0; i < 600; ++i) {
                all.push_back(static_cast<int>(rng() % static_cast<unsigned>(range)) - range / 2);
                m.add(all.back());
                std::vector<std::int64_t> v(all.end() - static_cast<std::ptrdiff_t>(std::min(window, all.size())), all.end());
                std::sort(v.begin(), v.end());
                const std::size_t n = v.size();
                CHECK_EQ(m.size(), n);
                CHECK_EQ(m.median(), static_cast<double>(v[(n - 1) / 2] + v[n / 2]) / 2);
            }
        }
    }
}

TEST("a window of 200,000 stays fast") {
    constexpr int n = 200'000;
    RollingMedian m(n);
    // Falling prices, so that each new one is the lowest in the window.
    for (int i = 0; i < 2 * n; ++i) {
        m.add(-2 * i);
        const int oldest = i < n ? 0 : i - n + 1;
        CHECK_EQ(m.median(), static_cast<double>(-oldest - i));
    }
}
