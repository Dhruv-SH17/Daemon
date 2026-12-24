#include "solution.hpp"
#include "harness.hpp"
#include <optional>
#include <random>

using Opt = std::optional<std::int64_t>;
constexpr std::int64_t kMax = INT64_MAX, kMin = INT64_MIN;

static std::string text(const Opt& o) { return o ? std::to_string(*o) : "empty"; }
static Opt want_add(std::int64_t a, std::int64_t b) {
    std::int64_t r;
    return __builtin_add_overflow(a, b, &r) ? Opt() : Opt(r);
}
static Opt want_mul(std::int64_t a, std::int64_t b) {
    std::int64_t r;
    return __builtin_mul_overflow(a, b, &r) ? Opt() : Opt(r);
}
static void check_both(std::int64_t a, std::int64_t b) {
    const std::string args = "(" + std::to_string(a) + ", " + std::to_string(b) + ")";
    const Opt s = checked_add(a, b), p = checked_mul(a, b);
    CHECK_MSG(s == want_add(a, b), "checked_add" + args + " | expected " + text(want_add(a, b)) + ", got " + text(s));
    CHECK_MSG(p == want_mul(a, b), "checked_mul" + args + " | expected " + text(want_mul(a, b)) + ", got " + text(p));
}

SAMPLE("add") {
    CHECK_EQ(text(checked_add(2, 3)), std::string("5"));
    CHECK_EQ(text(checked_add(kMax, 1)), std::string("empty"));
}

SAMPLE("multiply") {
    CHECK_EQ(text(checked_mul(-6, 7)), std::string("-42"));
    CHECK_EQ(text(checked_mul(kMin, -1)), std::string("empty"));
    CHECK_EQ(text(checked_mul(kMin, 1)), std::to_string(kMin));
}

TEST("every pair of edge values") {
    std::vector<std::int64_t> v{0, 1, -1, 2, -2, 3, -3, kMax, kMax - 1, kMin, kMin + 1, kMax / 2, kMin / 2, kMax / 3, kMin / 3,
                                kMax / 2 + 1, kMin / 2 - 1, 3037000499, 3037000500, -3037000499, -3037000500, 1LL << 32, -(1LL << 31)};
    for (auto a : v)
        for (auto b : v) check_both(a, b);
}

TEST("random values of every size") {
    std::mt19937_64 rng(42);
    for (int i = 0; i < 200'000; ++i) {
        const auto a = static_cast<std::int64_t>(rng()) >> (rng() % 64);
        const auto b = static_cast<std::int64_t>(rng()) >> (rng() % 64);
        check_both(a, b);
    }
}
