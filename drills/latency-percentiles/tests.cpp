#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Samples = std::vector<std::int64_t>;

SAMPLE("four samples") {
    const Samples s{10, 20, 30, 40};
    CHECK_EQ(percentile(s, 500), 20);
    CHECK_EQ(percentile(s, 501), 30);
    CHECK_EQ(percentile(s, 0), 10);
    CHECK_EQ(percentile(s, 1000), 40);
}

SAMPLE("summary of unsorted samples") {
    const auto r = summarise({5, 1, 900, 2});
    CHECK_EQ(r.p50, 2);
    CHECK_EQ(r.p99, 900);
    CHECK_EQ(r.p999, 900);
    CHECK_EQ(r.max, 900);
}

TEST("p99 of 100 samples isn't the maximum") {
    Samples s;
    for (int i = 100; i >= 1; --i) s.push_back(i);
    const auto r = summarise(s);
    CHECK_EQ(r.p50, 50);
    CHECK_EQ(r.p99, 99);
    CHECK_EQ(r.p999, 100);
    CHECK_EQ(r.max, 100);
}

TEST("one sample and no samples") {
    for (int p : {0, 1, 500, 999, 1000}) CHECK_EQ(percentile({7}, p), 7);
    CHECK_THROWS_AS(percentile({}, 500), std::invalid_argument);
    CHECK_THROWS_AS(summarise({}), std::invalid_argument);
}

TEST("matches the definition for every permille") {
    std::mt19937 rng(1);
    for (int n : {2, 3, 7, 10, 99, 100, 101, 250, 1000}) {
        Samples s;
        for (int i = 0; i < n; ++i) s.push_back(static_cast<std::int64_t>(rng() % 5000));
        std::sort(s.begin(), s.end());
        for (int p = 1; p <= 1000; ++p) {
            std::size_t i = 0;  // the first sample with enough samples at or below it
            while ((i + 1) * 1000 < s.size() * static_cast<std::size_t>(p)) ++i;
            CHECK_MSG(percentile(s, p) == s[i], "wrong sample for permille " + std::to_string(p) + " of " + std::to_string(n) + " samples");
        }
    }
}
