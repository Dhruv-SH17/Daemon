#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace {
using Limit = std::optional<std::int64_t>;

std::string text(const Limit& limit) { return limit ? std::to_string(*limit) : "no limit"; }
std::string text(const std::optional<Range>& r) {
    return r ? "[" + text(r->lowest) + ", " + text(r->highest) + "]" : "nullopt (can't be true)";
}

void check_gap(const Clocks& clocks, int a, int b, const std::optional<Range>& expected) {
    const std::optional<Range> actual = clocks.gap(a, b);
    CHECK_MSG(actual == expected, "gap(" + std::to_string(a) + ", " + std::to_string(b) + "): expected " + text(expected) + ", got " + text(actual));
}

// A slow but simple model: for each machine, go over every message until no limit gets tighter.
class Model {
public:
    Model(int machines, const std::vector<Message>& messages) {
        for (int source = 0; source < machines; ++source) {
            std::vector<Limit> most(static_cast<std::size_t>(machines));
            most[static_cast<std::size_t>(source)] = 0;
            bool changed = true;
            for (int round = 0; changed && round <= machines; ++round) {
                changed = false;
                for (const Message& m : messages) {
                    const Limit& from = most[static_cast<std::size_t>(m.from)];
                    Limit& to = most[static_cast<std::size_t>(m.to)];
                    if (from && (!to || *from + m.received - m.sent < *to)) to = *from + m.received - m.sent, changed = true;
                }
            }
            if (changed) possible = false;
            most_.push_back(most);
        }
    }
    std::optional<Range> gap(int a, int b) const {
        if (!possible) return std::nullopt;
        Range r;
        r.highest = most_[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)];
        if (const Limit back = most_[static_cast<std::size_t>(b)][static_cast<std::size_t>(a)]) r.lowest = -*back;
        return r;
    }
    bool possible = true;

private:
    std::vector<std::vector<Limit>> most_;
};

std::int64_t pick(std::mt19937_64& rng, std::int64_t lowest, std::int64_t highest) {
    return lowest + static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(highest - lowest + 1));
}

// A message between two different machines whose clocks are off by `offsets`. It takes up to `slowest`.
Message honest(std::mt19937_64& rng, const std::vector<std::int64_t>& offsets, std::int64_t slowest) {
    const int n = static_cast<int>(offsets.size());
    const int from = static_cast<int>(pick(rng, 0, n - 1)), to = static_cast<int>((from + pick(rng, 1, n - 1)) % n);
    const std::int64_t when = pick(rng, 30'000'000'000'000, 50'000'000'000'000);
    return {from, to, when + offsets[static_cast<std::size_t>(from)], when + pick(rng, 0, slowest) + offsets[static_cast<std::size_t>(to)]};
}

std::vector<std::int64_t> random_offsets(std::mt19937_64& rng, int machines, std::int64_t largest) {
    std::vector<std::int64_t> offsets;
    for (int i = 0; i < machines; ++i) offsets.push_back(pick(rng, -largest, largest));
    return offsets;
}

// What the last part did: work out the tightest limit for every pair from the direct ones.
void work_out_everything(std::vector<std::int64_t>& most, std::size_t n) {
    for (std::size_t via = 0; via < n; ++via)
        for (std::size_t a = 0; a < n; ++a) {
            if (most[a * n + via] == INT64_MAX) continue;
            for (std::size_t b = 0; b < n; ++b)
                if (most[via * n + b] != INT64_MAX) most[a * n + b] = std::min(most[a * n + b], most[a * n + via] + most[via * n + b]);
        }
}
}

SAMPLE("a range that narrows, and a message that's refused") {
    Clocks clocks(3, {});
    check_gap(clocks, 0, 2, Range{});
    CHECK(clocks.add({0, 1, 100, 130}));
    CHECK(clocks.add({1, 2, 300, 305}));
    check_gap(clocks, 0, 2, Range{std::nullopt, 35});
    CHECK(clocks.add({2, 0, 400, 380}));
    check_gap(clocks, 0, 2, Range{20, 35});
    CHECK(!clocks.add({0, 2, 500, 519}));
    check_gap(clocks, 0, 2, Range{20, 35});
    CHECK(clocks.add({0, 2, 500, 520}));
    check_gap(clocks, 0, 2, Range{20, 20});
}

TEST("messages in both directions") {
    const Clocks clocks(2, {{0, 1, 100, 130}, {1, 0, 200, 190}});
    check_gap(clocks, 0, 1, Range{10, 30});
    check_gap(clocks, 1, 0, Range{-30, -10});
}

TEST("messages in one direction limit one side") {
    const Clocks there(2, {{0, 1, 100, 130}, {0, 1, 100, 120}, {0, 1, 300, 340}});
    check_gap(there, 0, 1, Range{std::nullopt, 20});
    check_gap(there, 1, 0, Range{-20, std::nullopt});
    const Clocks back(2, {{1, 0, 100, 130}});
    check_gap(back, 0, 1, Range{-30, std::nullopt});
    check_gap(back, 1, 0, Range{std::nullopt, 30});
}

TEST("no messages, and a clock against itself") {
    const Clocks clocks(2, {});
    check_gap(clocks, 0, 1, Range{});
    check_gap(clocks, 1, 0, Range{});
    check_gap(clocks, 0, 0, Range{0, 0});
    check_gap(clocks, 1, 1, Range{0, 0});
}

TEST("messages that take no time leave one answer") {
    const Clocks clocks(2, {{0, 1, 100, 60}, {1, 0, 60, 100}});
    check_gap(clocks, 0, 1, Range{-40, -40});
    check_gap(clocks, 1, 0, Range{40, 40});
}

TEST("the first and last moments of the day") {
    constexpr std::int64_t day = 86'400'000'000'000;
    const Clocks clocks(2, {{0, 1, 0, day}, {1, 0, day, 0}});
    check_gap(clocks, 0, 1, Range{day, day});
    check_gap(clocks, 1, 0, Range{-day, -day});
}

TEST("two machines that never spoke") {
    const Clocks clocks(3, {{0, 1, 100, 130}, {1, 0, 200, 190}, {1, 2, 300, 305}, {2, 1, 400, 402}});
    check_gap(clocks, 0, 1, Range{10, 30});
    check_gap(clocks, 1, 2, Range{-2, 5});
    check_gap(clocks, 0, 2, Range{8, 35});
    check_gap(clocks, 2, 0, Range{-35, -8});
}

TEST("a route through others can be tighter than direct messages") {
    const Clocks clocks(3, {{0, 2, 0, 1000}, {2, 0, 1000, 1000}, {0, 1, 0, 10}, {1, 2, 0, 20}});
    check_gap(clocks, 0, 2, Range{0, 30});
}

TEST("machines with nothing between them have no limits") {
    const Clocks clocks(5, {{0, 1, 5, 9}, {2, 1, 5, 6}, {3, 4, 1, 1}});
    check_gap(clocks, 0, 1, Range{std::nullopt, 4});
    check_gap(clocks, 0, 2, Range{});
    check_gap(clocks, 1, 4, Range{});
    check_gap(clocks, 4, 3, Range{0, std::nullopt});
    check_gap(clocks, 2, 2, Range{0, 0});
}

TEST("messages given at the start and added later count the same") {
    Clocks clocks(4, {{0, 1, 100, 110}, {2, 3, 100, 110}});
    CHECK(clocks.add({1, 2, 100, 110}));
    check_gap(clocks, 0, 3, Range{std::nullopt, 30});
    CHECK(clocks.add({1, 2, 100, 500}));
    check_gap(clocks, 0, 3, Range{std::nullopt, 30});
    CHECK(!clocks.add({3, 0, 100, 69}));
    check_gap(clocks, 3, 0, Range{-30, std::nullopt});
    check_gap(clocks, 3, 3, Range{0, 0});
}

TEST("random messages match a simple model after each one") {
    std::mt19937_64 rng(4);
    int refused = 0;
    for (int round = 0; round < 60; ++round) {
        const int machines = static_cast<int>(pick(rng, 2, 8));
        const bool small = rng() % 2;
        const auto offsets = random_offsets(rng, machines, small ? 20 : 20'000'000'000'000);
        std::vector<Message> kept;
        for (std::int64_t i = pick(rng, 0, 4); i > 0; --i) kept.push_back(honest(rng, offsets, small ? 12 : 1'000'000'000));
        Clocks clocks(machines, kept);
        for (int step = 0; step < 40; ++step) {
            Message m = honest(rng, offsets, small ? 12 : 1'000'000'000);
            if (rng() % 4 == 0) m.received -= small ? 9 : 800'000'000;
            kept.push_back(m);
            const bool fits = Model(machines, kept).possible;
            if (!fits) kept.pop_back(), ++refused;
            CHECK_EQ(clocks.add(m), fits);
            const Model model(machines, kept);
            for (int a = 0; a < machines; ++a)
                for (int b = 0; b < machines; ++b) check_gap(clocks, a, b, model.gap(a, b));
        }
    }
    CHECK(refused > 50);
}

PERF_TEST("one message is far cheaper than working everything out again") {
    constexpr int machines = 200;
    constexpr std::size_t n = machines;
    std::mt19937_64 rng(5);
    const auto offsets = random_offsets(rng, machines, 20'000'000'000'000);
    std::vector<Message> start, live;
    for (int i = 0; i < 2000; ++i) start.push_back(honest(rng, offsets, 1'000'000'000));
    // Delays keep falling, so that many of the messages tell us something new.
    for (int i = 0; i < 1000; ++i) live.push_back(honest(rng, offsets, 100'000'000 - i * 99'000));

    std::vector<std::int64_t> direct(n * n, INT64_MAX);
    for (std::size_t i = 0; i < n; ++i) direct[i * n + i] = 0;
    for (const Message& m : start) {
        std::int64_t& limit = direct[static_cast<std::size_t>(m.from) * n + static_cast<std::size_t>(m.to)];
        limit = std::min(limit, m.received - m.sent);
    }
    const double again = jh::best_ns(5, [&] {
        auto most = direct;
        work_out_everything(most, n);
        jh::do_not_optimize(most.data());
    });

    Clocks clocks(machines, start);
    int accepted = 0;
    std::int64_t seen = 0;
    const double each = jh::best_ns(1, [&] {
        for (const Message& m : live) {
            accepted += clocks.add(m);
            if (const auto r = clocks.gap(m.to, (m.from + 1) % machines); r && r->highest) seen += *r->highest & 1;
        }
    }) / static_cast<double>(live.size());
    jh::do_not_optimize(seen);
    CHECK_EQ(accepted, 1000);
    jh::metric("working everything out again", again / 1000, "us");
    jh::metric("one message and one range", each / 1000, "us");
    CHECK_MSG(each * 6 < again, "a message and a range should take less than a sixth of the time of working everything out again");
}
