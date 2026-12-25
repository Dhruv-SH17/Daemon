#include "solution.hpp"
#include "harness.hpp"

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
        check_fee(version, expect);
    } catch (...) {
        if (expect.first.empty()) return "an exception escaped from your checks";
    }
    return expect.first;
}
template <class F> void accepts(F version) {
    const std::string why = verdict(version);
    CHECK_MSG(why.empty(), "your checks reject a rewrite that behaves the same. The first to fail: " + why);
}
template <class F> void catches(F version, const char* hint) {
    CHECK_MSG(!verdict(version).empty(), std::string("your checks accept a rewrite that behaves differently. Think about ") + hint);
}

namespace original {
// Don't change this. It's what clients are billed with.
inline int legacy_fee(int qty, int price, char venue, bool maker) {
    int f = 0;
    if (qty > 0) {
        f = qty * price / 1000;
        if (venue == 'X') {
            if (qty >= 500) f = f / 2;
            else f = f + 3;
        } else if (venue == 'D') {
            f = maker ? 0 : f * 2;
        }
        if (maker && venue != 'D') f = f - qty / 100;
        if (f < 1 && !maker) f = 1;
        if (f > 5000) f = 5000;
    }
    return f;
}
}  // namespace original

// The rewrite, with a switch for each mistake.
template <int Mistake> int rewrite(int qty, int price, char venue, bool maker) {
    if (qty <= 0) return 0;
    const int base = Mistake == 1 ? qty / 1000 * price : qty * price / 1000;
    if (venue == 'D') {
        if (maker) return 0;
        const int f = std::max(base * 2, 1);
        return Mistake == 2 ? f : std::min(f, 5000);
    }
    int f = base;
    if (venue == 'X') f = (Mistake == 3 ? qty > 500 : qty >= 500) ? base / 2 : base + 3;
    if (maker) {
        f -= qty / 100;
        if (Mistake == 4) f = std::max(f, 0);
        return Mistake == 5 ? std::min(base, 5000) - qty / 100 + (f - (base - qty / 100)) : std::min(f, 5000);
    }
    return std::min(Mistake == 6 ? f : std::max(f, 1), 5000);
}

SAMPLE("accepts the original") { accepts(original::legacy_fee); }
SAMPLE("catches rewrite 1") { catches(rewrite<1>, "where the rounding happens"); }
TEST("accepts a correct rewrite") { accepts(rewrite<0>); }
TEST("catches rewrite 2") { catches(rewrite<2>, "the largest fee, on every venue"); }
TEST("catches rewrite 3") { catches(rewrite<3>, "the exact values that the code compares with"); }
TEST("catches rewrite 4") { catches(rewrite<4>, "fees that aren't positive"); }
TEST("catches rewrite 5") { catches(rewrite<5>, "the order in which a rebate and a limit apply"); }
TEST("catches rewrite 6") { catches(rewrite<6>, "very small fees"); }
