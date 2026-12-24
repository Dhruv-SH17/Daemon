#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

namespace {
const char* text(Verdict v) {
    static const char* names[] = {"Accepted", "Halted", "Invalid", "TooLarge", "TooMuchNotional", "PositionLimit"};
    return names[static_cast<int>(v)];
}
}  // namespace

#define CHECK_VERDICT(actual, expected) CHECK_EQ(std::string(text(actual)), std::string(text(Verdict::expected)))

SAMPLE("open orders count towards the position limit") {
    RiskGate g({100, 1'000'000, 150});
    CHECK_VERDICT(g.check({1, Side::Buy, 50, 100}), Accepted);
    CHECK_VERDICT(g.check({2, Side::Buy, 50, 100}), PositionLimit);
    CHECK_VERDICT(g.check({3, Side::Sell, 50, 100}), Accepted);
    CHECK(g.on_fill(1, 40));
    CHECK_EQ(g.position(), 40);
    CHECK(g.on_cancel(1));
    CHECK_VERDICT(g.check({4, Side::Buy, 50, 100}), Accepted);   // 40 + 100
    CHECK_VERDICT(g.check({5, Side::Buy, 50, 11}), PositionLimit);
    CHECK_VERDICT(g.check({6, Side::Buy, 50, 10}), Accepted);
}

TEST("the first reason wins") {
    RiskGate g({100, 1000, 50});
    CHECK_VERDICT(g.check({1, Side::Buy, 0, 10}), Invalid);
    CHECK_VERDICT(g.check({1, Side::Buy, -5, 10}), Invalid);
    CHECK_VERDICT(g.check({1, Side::Buy, 10, 0}), Invalid);
    CHECK_VERDICT(g.check({1, Side::Buy, 100, 101}), TooLarge);
    CHECK_VERDICT(g.check({1, Side::Buy, 11, 100}), TooMuchNotional);
    CHECK_VERDICT(g.check({1, Side::Buy, 10, 100}), PositionLimit);
    CHECK_VERDICT(g.check({1, Side::Buy, 20, 50}), Accepted);
    CHECK_VERDICT(g.check({1, Side::Buy, 1, 101}), Invalid);
    g.halt();
    CHECK_VERDICT(g.check({2, Side::Buy, 0, 0}), Halted);
}

TEST("a refused order reserves nothing") {
    RiskGate g({100, 100'000, 100});
    for (std::uint64_t i = 0; i < 5; ++i) CHECK_VERDICT(g.check({i, Side::Buy, 10'000, 11}), TooMuchNotional);
    CHECK(!g.on_cancel(0));
    CHECK_VERDICT(g.check({9, Side::Buy, 1, 100}), Accepted);
}

TEST("sells and short positions") {
    RiskGate g({100, 1'000'000, 100});
    CHECK_VERDICT(g.check({1, Side::Sell, 1, 60}), Accepted);
    CHECK_VERDICT(g.check({2, Side::Sell, 1, 41}), PositionLimit);
    CHECK(g.on_fill(1, 60));
    CHECK_EQ(g.position(), -60);
    CHECK_VERDICT(g.check({3, Side::Buy, 1, 100}), Accepted);   // -60 + 100 = 40
    CHECK_VERDICT(g.check({4, Side::Buy, 1, 61}), PositionLimit);
    CHECK_VERDICT(g.check({5, Side::Sell, 1, 40}), Accepted);
}

TEST("bad fills and cancels change nothing") {
    RiskGate g({100, 1'000'000, 100});
    CHECK(!g.on_fill(1, 5));
    CHECK(!g.on_cancel(1));
    g.check({1, Side::Buy, 1, 10});
    CHECK(!g.on_fill(1, 11));
    CHECK(!g.on_fill(1, 0));
    CHECK(!g.on_fill(1, -1));
    CHECK_EQ(g.position(), 0);
    CHECK(g.on_fill(1, 10));
    CHECK(!g.on_fill(1, 1));
    CHECK(!g.on_cancel(1));
    CHECK_VERDICT(g.check({1, Side::Buy, 1, 10}), Accepted);   // a closed id can be used again
}

TEST("fills and cancels still work after a halt") {
    RiskGate g({100, 1'000'000, 100});
    g.check({1, Side::Buy, 1, 10});
    g.check({2, Side::Buy, 1, 10});
    g.halt();
    CHECK(g.on_fill(1, 4));
    CHECK(g.on_cancel(2));
    CHECK_EQ(g.position(), 4);
}

TEST("large values don't overflow") {
    constexpr std::int64_t big = (std::int64_t{1} << 31) - 1;
    RiskGate g({big, big, big});
    CHECK_VERDICT(g.check({1, Side::Buy, big, big}), TooMuchNotional);
    CHECK_VERDICT(g.check({1, Side::Buy, 1, big}), Accepted);
    CHECK_VERDICT(g.check({2, Side::Sell, 1, big}), Accepted);
}

TEST("matches a slow reference") {
    std::mt19937 rng(29);
    for (int round = 0; round < 50; ++round) {
        const Limits lim{30, 900, 60};
        RiskGate g(lim);
        std::map<std::uint64_t, Order> open;
        std::int64_t position = 0;
        for (int i = 0; i < 400; ++i) {
            const std::uint64_t id = rng() % 12;
            const auto q = static_cast<std::int64_t>(rng() % 34);
            if (rng() % 2) {
                const Order o{id, rng() % 2 ? Side::Buy : Side::Sell, static_cast<std::int64_t>(rng() % 40), q};
                std::int64_t worst = q;
                for (const auto& [k, x] : open) if (x.side == o.side) worst += x.quantity;
                worst += o.side == Side::Buy ? position : -position;
                const Verdict want = o.price <= 0 || q <= 0 || open.contains(id) ? Verdict::Invalid
                                     : q > lim.max_quantity                      ? Verdict::TooLarge
                                     : o.price * q > lim.max_notional            ? Verdict::TooMuchNotional
                                     : worst > lim.max_position                  ? Verdict::PositionLimit
                                                                                 : Verdict::Accepted;
                CHECK_EQ(std::string(text(g.check(o))), std::string(text(want)));
                if (want == Verdict::Accepted) open[id] = o;
            } else if (rng() % 2) {
                const auto it = open.find(id);
                const bool ok = it != open.end() && q > 0 && q <= it->second.quantity;
                CHECK_EQ(g.on_fill(id, q), ok);
                if (ok) {
                    position += it->second.side == Side::Buy ? q : -q;
                    if ((it->second.quantity -= q) == 0) open.erase(it);
                }
            } else {
                CHECK_EQ(g.on_cancel(id), open.erase(id) == 1);
            }
            CHECK_EQ(g.position(), position);
        }
    }
}
