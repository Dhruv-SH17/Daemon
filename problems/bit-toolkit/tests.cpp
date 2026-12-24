#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <cstdint>
#include <random>
#include <vector>

static std::vector<int> positions(std::uint64_t bits) {
    std::vector<int> v;
    for_each_set_bit(bits, [&](auto i) { v.push_back(static_cast<int>(i)); });
    return v;
}

SAMPLE("rounding and powers of two") {
    CHECK(is_pow2(64));
    CHECK(!is_pow2(65));
    CHECK_EQ(align_up(13, 8), 16);
    CHECK_EQ(next_pow2(100), 128);
}

SAMPLE("visits set bits from the lowest") {
    CHECK_EQ(positions(0b1010'0110), (std::vector<int>{1, 2, 5, 7}));
}

SAMPLE("finds the levels either side of a gap") {
    LevelBitmap<200> asks;
    asks.set(70);
    asks.set(150);
    CHECK_EQ(asks.find_next(71), 150);
    CHECK_EQ(asks.find_prev(71), 70);
    CHECK_EQ(asks.find_next(151), 200);
}

constexpr std::uint64_t kTop = std::uint64_t{1} << 63;
constexpr std::uint64_t kAll = ~std::uint64_t{0};

TEST("is_pow2 at the edges") {
    CHECK(!is_pow2(0));
    for (int i = 0; i < 64; ++i) CHECK(is_pow2(std::uint64_t{1} << i));
    for (int i = 2; i < 64; ++i) {
        CHECK(!is_pow2((std::uint64_t{1} << i) - 1));
        CHECK(!is_pow2((std::uint64_t{1} << i) + 1));
    }
    CHECK(!is_pow2(kAll));
}

TEST("align_up keeps aligned values and works on large ones") {
    CHECK_EQ(align_up(0, 64), 0);
    CHECK_EQ(align_up(1, 64), 64);
    CHECK_EQ(align_up(64, 64), 64);
    CHECK_EQ(align_up(65, 64), 128);
    CHECK_EQ(align_up(12345, 1), 12345);
    CHECK_EQ(align_up((std::uint64_t{1} << 40) + 1, 4096), (std::uint64_t{1} << 40) + 4096);
    CHECK_EQ(align_up(1, kTop), kTop);
    CHECK_EQ(align_up(kAll - 100, 64), kAll - 63);
}

TEST("next_pow2 at the edges") {
    CHECK_EQ(next_pow2(0), 1);
    CHECK_EQ(next_pow2(1), 1);
    CHECK_EQ(next_pow2(2), 2);
    CHECK_EQ(next_pow2(3), 4);
    for (int i = 2; i < 64; ++i) {
        const std::uint64_t p = std::uint64_t{1} << i;
        CHECK_EQ(next_pow2(p), p);
        CHECK_EQ(next_pow2(p - 1), p);
        CHECK_EQ(next_pow2(p + 1), i == 63 ? std::uint64_t{0} : p * 2);
    }
    CHECK_EQ(next_pow2(kAll), 0);
}

TEST("set bits at the edges") {
    CHECK_EQ(positions(0), std::vector<int>{});
    CHECK_EQ(positions(1), std::vector<int>{0});
    CHECK_EQ(positions(kTop), std::vector<int>{63});
    CHECK_EQ(positions(kTop | 1), (std::vector<int>{0, 63}));
    CHECK_EQ(positions(kAll).size(), 64);
}

TEST("everything works in constant expressions") {
    constexpr bool a = is_pow2(8);
    constexpr auto b = align_up(9, 8);
    constexpr auto c = next_pow2(9);
    constexpr int sum = [] {
        int s = 0;
        for_each_set_bit(0b1001, [&](auto i) { s += static_cast<int>(i); });
        return s;
    }();
    constexpr auto found = [] {
        LevelBitmap<130> m;
        m.set(3);
        m.set(129);
        m.clear(3);
        return std::array<std::size_t, 3>{m.find_next(0), m.find_prev(128), m.test(129) ? 1u : 0u};
    }();
    CHECK(a);
    CHECK_EQ(b, 16);
    CHECK_EQ(c, 16);
    CHECK_EQ(sum, 3);
    CHECK_EQ(found[0], 129);
    CHECK_EQ(found[1], 130);
    CHECK_EQ(found[2], 1);
}

TEST("an empty bitmap finds nothing") {
    LevelBitmap<100> m;
    for (std::size_t from : {0, 63, 64, 99, 100, 5000}) {
        CHECK_EQ(m.find_next(from), 100);
        CHECK_EQ(m.find_prev(from), 100);
    }
}

TEST("starting on a set level finds that level, at word boundaries too") {
    for (std::size_t level : {0, 1, 62, 63, 64, 65, 127, 128, 191}) {
        LevelBitmap<192> m;
        m.set(level);
        m.set(level);
        CHECK(m.test(level));
        CHECK_EQ(m.find_next(level), level);
        CHECK_EQ(m.find_prev(level), level);
        CHECK_EQ(m.find_next(0), level);
        CHECK_EQ(m.find_prev(191), level);
        CHECK_EQ(m.find_next(level + 1), 192);
        if (level > 0) CHECK_EQ(m.find_prev(level - 1), 192);
        m.clear(level);
        m.clear(level);
        CHECK(!m.test(level));
        CHECK_EQ(m.find_next(0), 192);
    }
}

TEST("a start beyond the last level") {
    LevelBitmap<70> m;
    m.set(69);
    CHECK_EQ(m.find_next(70), 70);
    CHECK_EQ(m.find_next(~std::size_t{0}), 70);
    CHECK_EQ(m.find_prev(70), 69);
    CHECK_EQ(m.find_prev(~std::size_t{0}), 69);
}

template <std::size_t N>
static void compare_with_reference(unsigned seed) {
    std::mt19937 rng(seed);
    LevelBitmap<N> m;
    std::vector<char> want(N, 0);
    for (int step = 0; step < 4000; ++step) {
        const std::size_t level = rng() % N;
        const bool on = rng() % 100 < 5;
        if (on) m.set(level);
        else m.clear(level);
        want[level] = on;
        const std::size_t from = rng() % (N + 3);
        std::size_t next = from;
        while (next < N && !want[next]) ++next;
        if (next > N) next = N;
        std::size_t prev = N;
        for (std::size_t i = 0; i < N && i <= from; ++i)
            if (want[i]) prev = i;
        CHECK_EQ(m.find_next(from), next);
        CHECK_EQ(m.find_prev(from), prev);
        CHECK_EQ(m.test(level), on);
    }
}

TEST("random updates agree with a simple reference") {
    compare_with_reference<1>(1);
    compare_with_reference<63>(2);
    compare_with_reference<64>(3);
    compare_with_reference<65>(4);
    compare_with_reference<300>(5);
}

PERF_TEST("find_next on a sparse book, against one level at a time") {
    constexpr std::size_t N = 1 << 16;
    static LevelBitmap<N> m;
    static std::array<std::uint64_t, N / 64> words{};
    std::size_t expected = 0;
    for (std::size_t i = 500; i < N; i += 1013) {
        m.set(i);
        words[i / 64] |= std::uint64_t{1} << (i % 64);
        ++expected;
    }
    const double fast = jh::best_ns(200, [&] {
        std::size_t count = 0;
        jh::do_not_optimize(m);
        for (std::size_t i = m.find_next(0); i < N; i = m.find_next(i + 1)) ++count;
        CHECK_EQ(count, expected);
    });
    const double slow = jh::best_ns(200, [&] {
        std::size_t count = 0;
        jh::do_not_optimize(words);
        for (std::size_t i = 0; i < N; ++i)
            if ((words[i / 64] >> (i % 64)) & 1) {
                jh::do_not_optimize(i);  // keeps this a search rather than a vectorised count
                ++count;
            }
        CHECK_EQ(count, expected);
    });
    jh::metric("per search", fast / static_cast<double>(expected), "ns");
    jh::metric("speedup", slow / fast, "x");
    CHECK_MSG(slow / fast >= 4, "find_next is less than 4 times faster than checking one level at a time");
}
