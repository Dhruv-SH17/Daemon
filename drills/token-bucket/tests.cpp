#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <random>

constexpr std::int64_t kSecond = 1'000'000'000;

SAMPLE("10 a second, in bursts of 2") {
    TokenBucket b(10, 2);
    CHECK(b.allow(0));
    CHECK(b.allow(0));
    CHECK(!b.allow(0));
    CHECK(!b.allow(99'999'999));
    CHECK(b.allow(100'000'000));
    CHECK(!b.allow(100'000'000));
}

TEST("the clock starts at the first call") {
    TokenBucket b(1, 1);
    CHECK(b.allow(500 * kSecond));
    CHECK(!b.allow(500 * kSecond + kSecond - 1));
    CHECK(b.allow(501 * kSecond));
}

TEST("the bucket never holds more than the burst") {
    TokenBucket b(100, 3);
    CHECK(b.allow(0));
    int allowed = 0;
    for (int i = 0; i < 10; ++i) allowed += b.allow(60 * kSecond);
    CHECK_EQ(allowed, 3);
}

TEST("asking every microsecond doesn't lose fractions") {
    TokenBucket b(1000, 1);
    int allowed = 0;
    for (std::int64_t us = 0; us < 100'000; ++us) allowed += b.allow(us * 1000);
    CHECK_EQ(allowed, 100);
}

TEST("a refusal takes nothing, and costs can be more than 1") {
    TokenBucket b(1, 10);
    CHECK(b.allow(0, 7));
    CHECK(!b.allow(0, 4));
    CHECK(b.allow(0, 3));
    CHECK(!b.allow(0, 1));
    CHECK(!b.allow(100 * kSecond, 11));
    CHECK(b.allow(100 * kSecond, 10));
    CHECK(!b.allow(200 * kSecond, std::numeric_limits<std::int64_t>::max()));
}

TEST("very long gaps don't overflow") {
    TokenBucket b(1'000'000, 1'000'000);
    CHECK(b.allow(0, 1'000'000));
    CHECK(!b.allow(0));
    CHECK(b.allow(std::numeric_limits<std::int64_t>::max(), 1'000'000));
    CHECK(!b.allow(std::numeric_limits<std::int64_t>::max()));
}

TEST("time going backwards counts as no time") {
    TokenBucket b(1, 1);
    CHECK(b.allow(10 * kSecond));
    CHECK(!b.allow(5 * kSecond));
    CHECK(!b.allow(10 * kSecond + kSecond / 2));
    CHECK(b.allow(11 * kSecond));
}

TEST("matches exact arithmetic") {
    std::mt19937_64 rng(19);
    for (int round = 0; round < 200; ++round) {
        const auto rate = static_cast<std::int64_t>(1 + rng() % 5000);
        const auto burst = static_cast<std::int64_t>(1 + rng() % 20);
        TokenBucket b(rate, burst);
        __int128 units = static_cast<__int128>(burst) * kSecond;
        std::int64_t now = 0;
        for (int i = 0; i < 200; ++i) {
            const auto gap = static_cast<std::int64_t>(rng() % 3'000'000);
            if (i > 0) {
                now += gap;
                units = std::min<__int128>(static_cast<__int128>(burst) * kSecond, units + static_cast<__int128>(gap) * rate);
            }
            const auto cost = static_cast<std::int64_t>(1 + rng() % 3);
            const bool want = units >= static_cast<__int128>(cost) * kSecond;
            if (want) units -= static_cast<__int128>(cost) * kSecond;
            CHECK_EQ(b.allow(now, cost), want);
        }
    }
}
