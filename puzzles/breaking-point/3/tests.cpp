#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr std::uint64_t top = std::uint64_t{1} << 62;

int budget_for(std::uint64_t max_load, int wrong) { return 4 * std::bit_width(max_load) + 16 * wrong + 16; }

struct Counter {
    std::uint64_t max_load;
    int wrong, budget, used = 0;
    void count(std::uint64_t load) {
        CHECK_MSG(load >= 1 && load <= max_load, "tried load " + std::to_string(load) + ", outside 1 to " + std::to_string(max_load));
        CHECK_MSG(++used <= budget, "used more than " + std::to_string(budget) + " tries with max_load " + std::to_string(max_load) + " and up to " + std::to_string(wrong) + " false results");
    }
};

// Decides whether to give a false result, while there are some left.
using Liar = std::function<bool(std::uint64_t load, bool truth)>;

// A threshold of max_load + 1 means that it never breaks.
void check(std::uint64_t max_load, std::uint64_t threshold, int wrong, const Liar& lie) {
    Counter counter{max_load, wrong, budget_for(max_load, wrong)};
    int left = wrong;
    const Probe probe = [&](std::uint64_t load) {
        counter.count(load);
        const bool truth = load >= threshold;
        if (left == 0 || !lie(load, truth)) return truth;
        --left;
        return !truth;
    };
    const std::optional<std::uint64_t> answer = breaking_point(probe, max_load, wrong);
    if (threshold > max_load) {
        CHECK_MSG(!answer, "it never breaks, but got " + std::to_string(answer.value_or(0)));
    } else {
        CHECK_MSG(answer.has_value(), "it breaks at " + std::to_string(threshold) + ", but got nullopt");
        CHECK_EQ(*answer, threshold);
    }
}

const Liar honest = [](std::uint64_t, bool) { return false; };
const Liar at_once = [](std::uint64_t, bool) { return true; };

// Runs every kind of liar that knows the answer.
void check_liars(std::uint64_t max_load, std::uint64_t threshold, int wrong, std::mt19937_64& rng) {
    check(max_load, threshold, wrong, honest);
    check(max_load, threshold, wrong, at_once);
    check(max_load, threshold, wrong, [&](std::uint64_t, bool) { return rng() % 3 == 0; });
    check(max_load, threshold, wrong, [&](std::uint64_t, bool) { return rng() % 20 == 0; });
    // Only lies beside the answer.
    check(max_load, threshold, wrong, [&](std::uint64_t load, bool) { return load == threshold || load + 1 == threshold; });
    // Only lies the first time that a load is tried.
    std::set<std::uint64_t> seen;
    check(max_load, threshold, wrong, [&](std::uint64_t load, bool) { return seen.insert(load).second && rng() % 4 == 0; });
    // Always lies about the first load that was tried.
    std::uint64_t first = 0;
    check(max_load, threshold, wrong, [&](std::uint64_t load, bool) { return load == (first ? first : first = load); });
    // Acts as if the answer were another one.
    for (std::uint64_t fake : {std::uint64_t{1}, threshold > 1 ? threshold - 1 : 2, threshold + 1, max_load + 1, rng() % (max_load + 1) + 1})
        check(max_load, threshold, wrong, [=](std::uint64_t load, bool truth) { return (load >= fake) != truth; });
}

// The worst rig: it has no answer in mind. Each time, it gives the result that leaves the most doubt, and
// makes sure that some answer still fits with no more than `wrong` false results. An answer is only right
// if nothing else fits.
void check_worst_rig(std::uint64_t max_load, int wrong, double discount) {
    struct Tally { int fine = 0, broke = 0; };
    std::map<std::uint64_t, Tally> results;
    Counter counter{max_load, wrong, budget_for(max_load, wrong)};

    // Calls visit(first, last, count) for each group of answers that disagree with the same `count` results.
    const auto each_group = [&](const auto& visit) {
        int count = 0;
        for (const auto& [load, t] : results) count += t.fine;
        std::uint64_t first = 1;
        for (const auto& [load, t] : results) {  // an answer up to `load` disagrees with "fine" there, and one above it with "broke"
            visit(first, load, count);
            count += t.broke - t.fine;
            first = load + 1;
        }
        visit(first, max_load + 1, count);
    };
    const auto doubt = [&] {
        double total = 0;
        each_group([&](std::uint64_t first, std::uint64_t last, int count) {
            if (count <= wrong && first <= last) total += static_cast<double>(last - first + 1) * std::pow(discount, wrong - count);
        });
        return total;
    };
    const Probe probe = [&](std::uint64_t load) {
        counter.count(load);
        Tally& t = results[load];
        ++t.broke;
        const double if_broke = doubt();
        --t.broke, ++t.fine;
        const double if_fine = doubt();
        if (if_fine >= if_broke) return false;
        --t.fine, ++t.broke;
        return true;
    };
    const std::optional<std::uint64_t> answer = breaking_point(probe, max_load, wrong);
    const std::uint64_t given = answer.value_or(max_load + 1);
    each_group([&](std::uint64_t first, std::uint64_t last, int count) {
        if (count > wrong || first > last || (first == given && last == given)) return;
        const std::uint64_t other = first == given ? last : first;
        const auto name = [&](std::uint64_t a) { return a > max_load ? std::string("nullopt") : std::to_string(a); };
        CHECK_MSG(false, "answered " + name(given) + ", but " + name(other) + " also fits the results, with " + std::to_string(count) + " of them false (up to " + std::to_string(wrong) + " can be)");
    });
}
}

SAMPLE("a rig that's always right") {
    check(1000, 700, 0, honest);
    check(1000, 1001, 0, honest);
    check(1000, 700, 3, honest);
}

SAMPLE("the first results are false") {
    check(1000, 700, 1, at_once);
    check(1000, 700, 3, at_once);
    check(1000, 1001, 3, at_once);
}

SAMPLE("a big rig with up to 10 false results") {
    check(top, 123'456'789, 10, honest);
    check(top, 123'456'789, 10, at_once);
}

TEST("every answer in small ranges, with every kind of liar") {
    std::mt19937_64 rng(1);
    for (std::uint64_t max_load : {1, 2, 3, 4, 7, 10, 17})
        for (int wrong : {0, 1, 2, 5})
            for (std::uint64_t t = 1; t <= max_load + 1; ++t) check_liars(max_load, t, wrong, rng);
}

TEST("huge ranges, with every kind of liar") {
    std::mt19937_64 rng(2);
    for (std::uint64_t max_load : {top, top - 1, std::uint64_t{1'000'000'007}})
        for (int wrong : {1, 3, 10, 20})
            for (std::uint64_t t : {std::uint64_t{1}, std::uint64_t{2}, max_load / 2, max_load / 2 + 1, max_load, max_load + 1}) check_liars(max_load, t, wrong, rng);
}

TEST("random ranges and answers, with every kind of liar") {
    std::mt19937_64 rng(3);
    for (int i = 0; i < 300; ++i) {
        const std::uint64_t max_load = (rng() >> (2 + rng() % 60)) + 1;
        check_liars(max_load, rng() % (max_load + 1) + 1, static_cast<int>(rng() % 12), rng);
    }
}

TEST("a rig that gives the most confusing result each time") {
    for (std::uint64_t max_load : {std::uint64_t{1}, std::uint64_t{2}, std::uint64_t{5}, std::uint64_t{100}, std::uint64_t{1'000'000}, top})
        for (int wrong : {0, 1, 2, 5, 10, 20})
            for (double discount : {1.5, 4.0, 10.0, 60.0}) check_worst_rig(max_load, wrong, discount);
}
