#include "solution.hpp"
#include "harness.hpp"
#include <random>

// Builds the exchange a real network would produce.
static Exchange simulate(std::int64_t start, std::int64_t offset, std::int64_t out, std::int64_t back, std::int64_t pause = 5000) {
    const std::int64_t t2 = start + out + offset, t3 = t2 + pause;
    return {start, t2, t3, t3 - offset + back};
}
static constexpr std::int64_t now = 1'800'000'000'000'000'000;

SAMPLE("the example") {
    const Exchange e{0, 1300, 5000, 4300};
    CHECK_EQ(offset_ns(e), 1000);
    CHECK_EQ(path_delay_ns(e), 300);
}

SAMPLE("a slave that is behind") {
    const Exchange e = simulate(1'000'000, -250, 400, 400);
    CHECK_EQ(offset_ns(e), -250);
    CHECK_EQ(path_delay_ns(e), 400);
}

TEST("timestamps from today") {
    const Exchange e = simulate(now, 123'457, 740, 740);
    CHECK_EQ(offset_ns(e), 123'457);
    CHECK_EQ(path_delay_ns(e), 740);
}

TEST("a known asymmetry is corrected") {
    const Exchange e = simulate(now, 77, 900, 500);
    CHECK_EQ(path_delay_ns(e), 700);
    CHECK_EQ(offset_ns(e), 277);
    CHECK_EQ(offset_ns(e, 400), 77);
    const Exchange f = simulate(now, 77, 500, 900);
    CHECK_EQ(offset_ns(f), -123);
    CHECK_EQ(offset_ns(f, -400), 77);
}

TEST("the exchange with the smallest delay wins") {
    const std::vector<Exchange> v{simulate(now, 10, 5000, 300), simulate(now, 10, 300, 300), simulate(now, 10, 300, 90000)};
    CHECK_EQ(best_offset_ns(v), 10);
    const std::vector<Exchange> tie{simulate(now, 1, 400, 400), simulate(now, 2, 300, 300), simulate(now, 3, 300, 300)};
    CHECK_EQ(best_offset_ns(tie), 2);
    CHECK_EQ(best_offset_ns(std::vector<Exchange>{simulate(now, -9, 4, 4)}), -9);
}

TEST("random exchanges") {
    std::mt19937_64 rng(12);
    for (int i = 0; i < 10000; ++i) {
        const auto offset = static_cast<std::int64_t>(rng() % 2'000'000'000) - 1'000'000'000;
        const auto delay = static_cast<std::int64_t>(rng() % 100'000);
        const auto extra = static_cast<std::int64_t>(rng() % 1000) * 2;
        const Exchange e = simulate(now + i, offset, delay + extra, delay);
        CHECK_EQ(offset_ns(e, extra), offset);
        CHECK_EQ(path_delay_ns(e), delay + extra / 2);
    }
}
