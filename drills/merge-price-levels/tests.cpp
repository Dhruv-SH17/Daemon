#include "solution.hpp"
#include "harness.hpp"
#include <functional>
#include <map>
#include <random>
using L = std::vector<Level>;
namespace {
std::string text(const L& v) {
    std::string s = "{";
    for (const auto& x : v) s += " " + std::to_string(x.price) + "x" + std::to_string(x.qty);
    return s + " }";
}
void expect(const L& a, const L& b, const L& want) {
    const L got = merge_bids(a, b);
    CHECK_MSG(got == want, "merging " + text(a) + " and " + text(b) + ": expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the example") { expect({{101, 5}, {99, 2}}, {{100, 1}, {99, 4}}, {{101, 5}, {100, 1}, {99, 6}}); }

SAMPLE("one side empty, and leftovers on either side") {
    expect({}, {}, {});
    expect({{5, 1}}, {}, {{5, 1}});
    expect({}, {{5, 1}}, {{5, 1}});
    expect({{9, 1}}, {{5, 1}, {4, 1}}, {{9, 1}, {5, 1}, {4, 1}});
}

TEST("random ladders match a map") {
    std::mt19937 rng(5);
    for (int round = 0; round < 3000; ++round) {
        std::map<std::int64_t, std::int64_t, std::greater<>> a, b, all;
        for (int i = 0; i < 6; ++i) {
            if (rng() % 3) a[static_cast<int>(rng() % 12) - 6] = 1 + static_cast<int>(rng() % 9);
            if (rng() % 3) b[static_cast<int>(rng() % 12) - 6] = 1 + static_cast<int>(rng() % 9);
        }
        L va, vb, want;
        for (auto [p, q] : a) va.push_back({p, q}), all[p] += q;
        for (auto [p, q] : b) vb.push_back({p, q}), all[p] += q;
        for (auto [p, q] : all) want.push_back({p, q});
        expect(va, vb, want);
    }
}

TEST("200,000 levels a side") {
    L a, b;
    for (int i = 200'000; i > 0; --i) a.push_back({2 * i, 1}), b.push_back({2 * i + i % 2, 2});
    const L got = merge_bids(a, b);
    CHECK_EQ(got.size(), 300'000);
    std::int64_t total = 0;
    for (const auto& x : got) total += x.qty;
    CHECK_EQ(total, 600'000);
}
