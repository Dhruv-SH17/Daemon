#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

struct TooLong {};

struct Result {
    std::map<int, double> chance;  // of each returned value
    double unfinished = 0;         // chance of needing more than the limit
    double flips = 0;              // average flips, counting unfinished calls as the limit
};

// Follows every sequence of up to `limit` flips, where a flip is true with probability p.
template <class Fn>
Result every_sequence(double p, std::size_t limit, Fn fn) {
    Result r;
    std::vector<bool> path;
    for (;;) {
        std::size_t at = 0;
        auto flip = [&]() -> bool {
            if (at == limit) throw TooLong{};
            if (at == path.size()) path.push_back(false);
            return path[at++];
        };
        bool done = true;
        int value = 0;
        try { value = static_cast<int>(fn(flip)); } catch (const TooLong&) { done = false; }
        double w = 1;
        for (bool b : path) w *= b ? p : 1 - p;
        r.flips += w * static_cast<double>(path.size());
        (done ? r.chance[value] : r.unfinished) += w;
        CHECK_MSG(r.unfinished < 0.1, "too many calls need more than " + std::to_string(limit) + " flips");
        while (!path.empty() && path.back()) path.pop_back();
        if (path.empty()) return r;
        path.back() = true;
    }
}

static void check_flip(double p) {
    const Result r = every_sequence(p, 20, [](auto& flip) { return fair_flip(flip); });
    const std::string coin = "with p = " + jh::show(p) + ", ";
    for (int side : {0, 1}) {
        const auto it = r.chance.find(side);
        const double got = it == r.chance.end() ? 0 : it->second;
        CHECK_MSG(got <= 0.5 + 1e-9 && got >= 0.5 - r.unfinished - 1e-9,
                  coin + (side ? "true" : "false") + " has probability about " + jh::show(got));
    }
    CHECK_MSG(r.flips <= 1 / (p * (1 - p)) + 1e-9, coin + "it used too many flips on average");
}

static void check_roll(int sides, std::size_t limit) {
    const Result r = every_sequence(0.5, limit, [&](auto& flip) { return fair_roll(flip, sides); });
    const double want = 1.0 / sides;
    const std::string die = "with " + std::to_string(sides) + " sides, ";
    for (auto [v, w] : r.chance) CHECK_MSG(v >= 1 && v <= sides, die + "it returned " + std::to_string(v));
    for (int v = 1; v <= sides; ++v) {
        const auto it = r.chance.find(v);
        const double got = it == r.chance.end() ? 0 : it->second;
        CHECK_MSG(got <= want + 1e-9 && got >= want - r.unfinished - 1e-9,
                  die + std::to_string(v) + " has probability about " + jh::show(got) + ", not " + jh::show(want));
    }
    int k = 0;
    while ((1 << k) < sides) ++k;
    CHECK_MSG(r.flips <= 2 * k + 1e-9, die + "it used too many flips on average");
}

SAMPLE("a 30% coin gives a fair flip") { check_flip(0.3); }
SAMPLE("a fair coin gives a fair six-sided die") { check_roll(6, 21); }

TEST("coins with other biases") {
    check_flip(0.5);
    check_flip(0.7);
    check_flip(0.2);
}

TEST("dice with other numbers of sides") {
    check_roll(2, 10);
    check_roll(3, 16);
    check_roll(4, 10);
    check_roll(5, 18);
    check_roll(7, 18);
    check_roll(8, 12);
    check_roll(10, 16);
}

TEST("a one-sided die") {
    bool b = false;
    CHECK_EQ(fair_roll([&] { return b = !b; }, 1), 1);
}
