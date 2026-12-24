#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <random>

SAMPLE("the example") {
    RateLimiter r(2, 1000);
    CHECK(r.allow(0));
    CHECK(r.allow(900));
    CHECK(!r.allow(950));
    CHECK(r.allow(1000));
    CHECK(!r.allow(1500));
}

SAMPLE("refused orders don't count") {
    RateLimiter r(1, 100);
    CHECK(r.allow(10));
    CHECK(!r.allow(60));
    CHECK(!r.allow(109));
    CHECK(r.allow(110));
}

TEST("a burst at one instant") {
    RateLimiter r(3, 5);
    for (int i = 0; i < 3; ++i) CHECK(r.allow(0));
    CHECK(!r.allow(0));
    CHECK(!r.allow(4));
    for (int i = 0; i < 3; ++i) CHECK(r.allow(5));
    CHECK(!r.allow(5));
}

TEST("a burst across the edge of a clock window") {
    RateLimiter r(2, 1000);
    CHECK(r.allow(1998));
    CHECK(r.allow(1999));
    CHECK(!r.allow(2000));
    CHECK(!r.allow(2997));
    CHECK(r.allow(2998));
}

TEST("realistic timestamps") {
    const std::int64_t t0 = 1'700'000'000'000'000'000;
    RateLimiter r(1, 1'000'000'000);
    CHECK(r.allow(t0));
    CHECK(!r.allow(t0 + 999'999'999));
    CHECK(r.allow(t0 + 1'000'000'000));
}

TEST("matches a full history, without allocating") {
    std::mt19937 rng(2);
    for (int round = 0; round < 50; ++round) {
        const std::size_t limit = 1 + rng() % 6;
        const std::int64_t window = 1 + static_cast<std::int64_t>(rng() % 40);
        RateLimiter r(limit, window);
        std::vector<std::int64_t> sent;
        std::int64_t now = 0;
        for (int i = 0; i < 500; ++i) {
            now += static_cast<std::int64_t>(rng() % 12);
            std::size_t recent = 0;
            for (std::int64_t t : sent) recent += now - t < window;
            const auto before = jh::alloc_count();
            const bool got = r.allow(now);
            CHECK_EQ(jh::alloc_count() - before, 0);
            CHECK_EQ(got, recent < limit);
            if (got) sent.push_back(now);
        }
    }
}
