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
        check_session(version, expect);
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

auto correct_a = [](int m, int o, int c) { return o <= c ? m >= o && m < c : m >= o || m < c; };
auto correct_b = [](int m, int o, int c) { return (m - o + 1440) % 1440 < (c - o + 1440) % 1440; };
auto v1 = [](int m, int o, int c) { return o <= c ? m >= o && m <= c && o != c : m >= o || m < c; };
auto v2 = [](int m, int o, int c) { return o <= c ? m > o && m < c : m >= o || m < c; };
auto v3 = [](int m, int o, int c) { return o < c ? m >= o && m < c : m >= o || m < c; };
auto v4 = [](int m, int o, int c) { return o <= c ? m >= o && m < c : m >= o || m <= c; };
auto v5 = [](int m, int o, int c) { return o <= c ? m >= o && m < c : m >= o; };

SAMPLE("accepts a correct version") { accepts(correct_a); }
SAMPLE("catches version 1") { catches(v1, "the end of a day session"); }
TEST("accepts another correct version") { accepts(correct_b); }
TEST("catches version 2") { catches(v2, "the start of a day session"); }
TEST("catches version 3") { catches(v3, "the third rule"); }
TEST("catches version 4") { catches(v4, "the end of an overnight session"); }
TEST("catches version 5") { catches(v5, "both sides of midnight"); }
