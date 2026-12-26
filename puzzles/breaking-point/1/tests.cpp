#include "solution.hpp"
#include "harness.hpp"
#include <bit>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <random>
#include <string>

namespace {
constexpr std::uint64_t top = std::uint64_t{1} << 62;

// A threshold of max_load + 1 means that it never breaks.
void check(std::uint64_t max_load, std::uint64_t threshold) {
    const int budget = std::bit_width(max_load) + 2;
    int used = 0;
    const Probe probe = [&](std::uint64_t load) {
        CHECK_MSG(load >= 1 && load <= max_load, "tried load " + std::to_string(load) + ", outside 1 to " + std::to_string(max_load));
        CHECK_MSG(++used <= budget, "used more than " + std::to_string(budget) + " tries with max_load " + std::to_string(max_load));
        return load >= threshold;
    };
    const std::optional<std::uint64_t> answer = breaking_point(probe, max_load);
    if (threshold > max_load) {
        CHECK_MSG(!answer, "it never breaks, but got " + std::to_string(answer.value_or(0)));
    } else {
        CHECK_MSG(answer.has_value(), "it breaks at " + std::to_string(threshold) + ", but got nullopt");
        CHECK_EQ(*answer, threshold);
    }
}
}

SAMPLE("breaks at 700") { check(1000, 700); }

SAMPLE("never breaks") { check(1000, 1001); }

SAMPLE("breaks at the first load, or only at the last") {
    check(1000, 1);
    check(1000, 1000);
}

TEST("every answer in every small range") {
    for (std::uint64_t max_load = 1; max_load <= 130; ++max_load)
        for (std::uint64_t t = 1; t <= max_load + 1; ++t) check(max_load, t);
}

TEST("huge ranges") {
    for (std::uint64_t max_load : {top, top - 1, top / 2 + 1})
        for (std::uint64_t t : {std::uint64_t{1}, std::uint64_t{2}, max_load / 2, max_load / 2 + 1, max_load - 1, max_load, max_load + 1}) check(max_load, t);
}

TEST("random ranges and answers") {
    std::mt19937_64 rng(4);
    for (int i = 0; i < 5000; ++i) {
        const std::uint64_t max_load = (rng() >> (2 + rng() % 60)) + 1;
        check(max_load, rng() % (max_load + 1) + 1);
    }
}
