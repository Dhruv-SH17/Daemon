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

TEST("random logs match the tightest messages") {
    std::mt19937_64 rng(1);
    for (int round = 0; round < 500; ++round) {
        std::vector<Message> log;
        const int count = static_cast<int>(rng() % 6);
        Limit lowest, highest;
        for (int i = 0; i < count; ++i) {
            const int from = static_cast<int>(rng() % 2);
            const auto sent = static_cast<std::int64_t>(rng() % 40);
            const std::int64_t received = std::max<std::int64_t>(0, sent + static_cast<std::int64_t>(rng() % 40) - (from ? 20 : 5));
            log.push_back({from, 1 - from, sent, received});
            if (from == 0) highest = highest ? std::min(*highest, received - sent) : received - sent;
            else lowest = lowest ? std::max(*lowest, sent - received) : sent - received;
        }
        const Clocks clocks(2, log);
        if (lowest && highest && *lowest > *highest) {
            check_gap(clocks, 0, 1, std::nullopt);
        } else {
            check_gap(clocks, 0, 1, Range{lowest, highest});
        }
    }
}
