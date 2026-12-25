#include "solution.hpp"
#include "harness.hpp"

using i64 = std::int64_t;

struct Expect {
    std::string first;  // the first check that failed
    void operator()(bool ok, std::string_view what = "") {
        if (!ok && first.empty()) first = what.empty() ? "a check without a name" : what;
    }
};

// The first check that rejects this version, or nothing if they all pass.
template <class F> std::string verdict(F version) {
    Expect expect;
    try {
        check_rounder(version, expect);
    } catch (...) {
        if (expect.first.empty()) return "an exception escaped from your checks";
    }
    return expect.first;
}
template <class F> void accepts(F version) {
    const std::string why = verdict(version);
    CHECK_MSG(why.empty(), "your checks reject a correct version. The first to fail: " + why);
}
template <class F> void catches(F version, const char* hint) {
    CHECK_MSG(!verdict(version).empty(), std::string("your checks accept this broken version. Think about ") + hint);
}

i64 down(i64 p, i64 t) { return p - ((p % t) + t) % t; }
i64 up(i64 p, i64 t) { return -down(-p, t); }

auto correct_a = [](i64 p, i64 t, Side s) { return s == Side::buy ? down(p, t) : up(p, t); };
auto correct_b = [](i64 p, i64 t, Side s) {
    i64 q = p / t;
    if (p % t != 0) {
        if (s == Side::buy && p < 0) --q;
        if (s == Side::sell && p > 0) ++q;
    }
    return q * t;
};
auto v1 = [](i64 p, i64 t, Side) { return down(p, t); };
auto v2 = [](i64 p, i64 t, Side s) { return s == Side::buy ? p / t * t : up(p, t); };
auto v3 = [](i64 p, i64 t, Side s) { return s == Side::buy ? down(p, t) : down(p, t) + t; };
auto v4 = [](i64 p, i64 t, Side s) { return s == Side::buy ? down(p, t) : (p + t - 1) / t * t; };
auto v5 = [](i64 p, i64 t, Side s) { return s == Side::buy ? down(p + t / 2, t) : up(p, t); };
auto v6 = [](i64 p, i64 t, Side s) { return correct_a(static_cast<std::int32_t>(p), t, s); };

SAMPLE("accepts a correct version") { accepts(correct_a); }
SAMPLE("catches version 1") { catches(v1, "what changes when the side changes"); }
TEST("accepts another correct version") { accepts(correct_b); }
TEST("catches version 2") { catches(v2, "which way integer division rounds"); }
TEST("catches version 3") { catches(v3, "a price that needs no rounding"); }
TEST("catches version 4") { catches(v4, "sells on the other side of zero"); }
TEST("catches version 5") { catches(v5, "where between two ticks the price is"); }
TEST("catches version 6") { catches(v6, "the full range of prices"); }
