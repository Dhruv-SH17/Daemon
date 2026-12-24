#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<Slot>;
namespace {
void expect(const V& slots, int lots, int cap, std::optional<std::int64_t> want) {
    const auto p = cheapest_schedule(slots, lots, cap);
    if (!want) {
        CHECK_MSG(!p, "expected nullopt, because the position can't be sold in time");
        return;
    }
    CHECK_MSG(p.has_value(), "got nullopt, but there is a plan with cost " + std::to_string(*want));
    CHECK_EQ(p->cost, *want);
    CHECK_EQ(p->sells.size(), slots.size());
    int left = lots;
    std::int64_t cost = 0;
    for (std::size_t t = 0; t < slots.size(); ++t) {
        const std::int64_t q = p->sells[t];
        CHECK_MSG(q >= 0 && q <= cap && q <= left, "slot " + std::to_string(t) + " sells " + std::to_string(q) + ", which isn't allowed");
        left -= static_cast<int>(q);
        cost += slots[t].impact * q * q + (q > 0 ? slots[t].fee : 0) + slots[t].risk * left;
    }
    CHECK_MSG(left == 0, std::to_string(left) + " lots are left unsold");
    CHECK_MSG(cost == *want, "the plan " + jh::show(p->sells) + " costs " + std::to_string(cost) + ", not " + std::to_string(*want));
}
std::optional<std::int64_t> slow(const V& s, std::size_t t, int left, int cap) {
    if (t == s.size()) return left == 0 ? std::optional<std::int64_t>(0) : std::nullopt;
    std::optional<std::int64_t> best;
    for (int q = 0; q <= std::min(left, cap); ++q)
        if (const auto rest = slow(s, t + 1, left - q, cap)) {
            const std::int64_t c = *rest + s[t].impact * q * q + (q ? s[t].fee : 0) + s[t].risk * (left - q);
            if (!best || c < *best) best = c;
        }
    return best;
}
}  // namespace

SAMPLE("no fees: spread it out") { expect({{1, 0, 1}, {1, 0, 1}}, 4, 4, 10); }

SAMPLE("a fee makes one trade better") { expect({{1, 100, 1}, {1, 100, 1}}, 4, 4, 116); }

SAMPLE("not enough time") {
    expect({{1, 0, 1}}, 4, 3, std::nullopt);
    expect({}, 1, 5, std::nullopt);
    expect({{1, 0, 1}}, 1, 0, std::nullopt);
}

TEST("nothing to sell") {
    expect({}, 0, 5, 0);
    expect({{5, 5, 5}, {5, 5, 5}}, 0, 0, 0);
}

TEST("the limit decides the plan") { expect({{1, 0, 0}, {1000, 0, 0}, {1000, 0, 0}}, 9, 3, 9 + 9000 + 9000); }

TEST("it can be worth waiting") { expect({{100, 0, 1}, {100, 0, 1}, {1, 7, 1}}, 5, 5, 5 + 5 + 25 + 7); }

TEST("random schedules match a full search") {
    std::mt19937 rng(58);
    for (int round = 0; round < 1500; ++round) {
        V s(rng() % 5);
        for (auto& x : s) x = {static_cast<int>(rng() % 5), static_cast<int>(rng() % 2 * (rng() % 30)), static_cast<int>(rng() % 6)};
        const int lots = static_cast<int>(rng() % 9), cap = static_cast<int>(rng() % 7);
        expect(s, lots, cap, slow(s, 0, lots, cap));
    }
}

TEST("100 slots and 1,000 lots") {
    expect(V(100, {1, 0, 0}), 1000, 100, 100 * 10 * 10);
    expect(V(100, {1'000'000, 0, 0}), 1000, 10, 10'000'000'000);
    // With this fee, 1,000 lots are best sold in 10 blocks of 100.
    expect(V(100, {1, 10'000, 0}), 1000, 300, 10 * 100 * 100 + 10 * 10'000);
    // The largest inputs. This checks that the plan really has the cost it claims.
    const V steep(100, {1'000'000, 1'000'000'000, 1'000'000});
    const auto p = cheapest_schedule(steep, 1000, 1000);
    CHECK(p.has_value());
    expect(steep, 1000, 1000, p->cost);
}
