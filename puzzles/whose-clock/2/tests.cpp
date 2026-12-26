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
}

SAMPLE("messages in both directions") {
    const Clocks clocks(2, {{0, 1, 100, 130}, {1, 0, 200, 190}});
    check_gap(clocks, 0, 1, Range{10, 30});
    check_gap(clocks, 1, 0, Range{-30, -10});
}

SAMPLE("a log that can't be true") {
    const Clocks clocks(2, {{0, 1, 100, 105}, {1, 0, 200, 190}});
    check_gap(clocks, 0, 1, std::nullopt);
    check_gap(clocks, 1, 0, std::nullopt);
    check_gap(clocks, 0, 0, std::nullopt);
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

SAMPLE("two machines that never spoke") {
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

TEST("three machines contradict each other, though no two do") {
    const Clocks clocks(4, {{0, 1, 100, 90}, {1, 2, 100, 90}, {2, 0, 100, 119}});
    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b) check_gap(clocks, a, b, std::nullopt);
    const Clocks exact(4, {{0, 1, 100, 90}, {1, 2, 100, 90}, {2, 0, 100, 120}});
    check_gap(exact, 0, 2, Range{-20, -20});
    check_gap(exact, 0, 3, Range{});
}

TEST("random logs match a simple model") {
    std::mt19937_64 rng(2);
    int impossible = 0;
    for (int round = 0; round < 400; ++round) {
        const int machines = static_cast<int>(pick(rng, 2, 9));
        const bool small = rng() % 2;
        const auto offsets = random_offsets(rng, machines, small ? 20 : 20'000'000'000'000);
        std::vector<Message> log;
        for (std::int64_t i = pick(rng, 0, machines * 3); i > 0; --i) {
            log.push_back(honest(rng, offsets, small ? 10 : 1'000'000'000));
            if (rng() % 15 == 0) log.back().received -= small ? 12 : 1'200'000'000;
        }
        const Clocks clocks(machines, log);
        const Model model(machines, log);
        impossible += !model.possible;
        for (int a = 0; a < machines; ++a)
            for (int b = 0; b < machines; ++b) check_gap(clocks, a, b, model.gap(a, b));
    }
    CHECK(impossible > 20 && impossible < 200);
}

TEST("a chain of 200 machines, at the largest size") {
    constexpr std::int64_t day = 86'400'000'000'000;
    std::vector<Message> log;
    for (int i = 0; i + 1 < 200; ++i) log.push_back({i, i + 1, 0, day});
    const Clocks clocks(200, log);
    check_gap(clocks, 0, 199, Range{std::nullopt, 199 * day});
    check_gap(clocks, 199, 0, Range{-199 * day, std::nullopt});
    check_gap(clocks, 150, 50, Range{-100 * day, std::nullopt});
}

TEST("200 machines that all contradict each other") {
    std::vector<Message> log;
    for (int a = 0; a < 200; ++a)
        for (int b = 0; b < 200; ++b)
            if (a != b) log.push_back({a, b, 80'000'000'000'000, 5});
    const Clocks clocks(200, log);
    check_gap(clocks, 0, 199, std::nullopt);
    check_gap(clocks, 7, 7, std::nullopt);
}

TEST("100,000 messages between 200 machines") {
    std::mt19937_64 rng(3);
    const auto offsets = random_offsets(rng, 200, 20'000'000'000'000);
    std::vector<Message> log;
    for (int i = 0; i < 100'000; ++i) log.push_back(honest(rng, offsets, 1'000'000));
    const Clocks clocks(200, log);
    for (std::size_t a = 0; a < 200; ++a)
        for (std::size_t b = 0; b < 200; ++b) {
            const std::optional<Range> r = clocks.gap(static_cast<int>(a), static_cast<int>(b));
            CHECK_MSG(r && r->lowest && r->highest, "every pair should have both limits");
            const std::int64_t real = offsets[b] - offsets[a];
            CHECK_MSG(*r->lowest <= real && real <= *r->highest, "the range leaves out the real gap");
        }
}
