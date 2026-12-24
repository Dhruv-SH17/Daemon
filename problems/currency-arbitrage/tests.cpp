#include "solution.hpp"
#include "harness.hpp"
#include <cmath>
#include <map>
#include <random>
using Q = std::vector<Quote>;
namespace {
void check_loop(int n, const Q& quotes) {
    const auto loop = find_arbitrage(n, quotes);
    CHECK_MSG(!loop.empty(), "there is a profitable loop, but none was returned");
    std::map<std::pair<int, int>, double> rate;
    for (const auto& q : quotes) rate[{q.from, q.to}] = q.rate;
    std::vector<bool> seen(static_cast<std::size_t>(n));
    double product = 1;
    for (std::size_t i = 0; i < loop.size(); ++i) {
        const int a = loop[i], b = loop[(i + 1) % loop.size()];
        CHECK_MSG(a >= 0 && a < n, "there is no currency " + std::to_string(a));
        CHECK_MSG(!seen[static_cast<std::size_t>(a)], "currency " + std::to_string(a) + " is listed twice");
        seen[static_cast<std::size_t>(a)] = true;
        const auto it = rate.find({a, b});
        CHECK_MSG(it != rate.end(), "there is no quote from " + std::to_string(a) + " to " + std::to_string(b));
        product *= it->second;
    }
    CHECK_MSG(product > 1 + 1e-10, "the loop " + jh::show(loop) + " doesn't make a profit: its rates multiply to " + jh::show(product));
}
void check_none(int n, const Q& quotes) { CHECK_EQ(find_arbitrage(n, quotes), std::vector<int>{}); }

// Every pair is quoted at the ratio of two fixed values, so every loop multiplies to 1.
Q consistent(int n, std::mt19937& rng, double cut = 0) {
    std::vector<double> value(static_cast<std::size_t>(n));
    for (auto& v : value) v = std::exp(static_cast<double>(rng() % 1000) / 200.0);
    Q q;
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (a != b) q.push_back({a, b, value[static_cast<std::size_t>(a)] / value[static_cast<std::size_t>(b)] * (1 - cut)});
    std::shuffle(q.begin(), q.end(), rng);
    return q;
}
}  // namespace

SAMPLE("a loop of three") { check_loop(3, {{0, 1, 0.9}, {1, 2, 0.8}, {2, 0, 1.4}}); }

SAMPLE("breaking even isn't a profit") { check_none(2, {{0, 1, 2.0}, {1, 0, 0.5}}); }

SAMPLE("a loop of two") { check_loop(2, {{0, 1, 2.0}, {1, 0, 0.51}}); }

TEST("no quotes, and no loops") {
    check_none(1, {});
    check_none(5, {});
    check_none(4, {{0, 1, 9}, {1, 2, 9}, {2, 3, 9}, {0, 3, 9}});
}

TEST("a loop that can't be reached from currency 0") {
    check_loop(6, {{0, 1, 1.0}, {1, 0, 0.9}, {3, 4, 1.1}, {4, 5, 1.0}, {5, 3, 1.0}});
}

TEST("currencies that are only downstream of the loop") {
    // 1 and 2 make a loop. 0, 3, 4 and 5 keep improving because of it, but aren't in it.
    check_loop(6, {{2, 3, 5.0}, {3, 4, 5.0}, {4, 5, 5.0}, {5, 0, 5.0}, {1, 2, 1.01}, {2, 1, 1.0}});
    check_loop(6, {{5, 0, 5.0}, {4, 5, 5.0}, {3, 4, 5.0}, {2, 3, 5.0}, {2, 1, 1.0}, {1, 2, 1.01}});
}

TEST("random markets match an exhaustive search") {
    std::mt19937 rng(50);
    int with = 0, without = 0;
    for (int round = 0; round < 3000; ++round) {
        const int n = 2 + static_cast<int>(rng() % 4);
        Q q;
        for (int a = 0; a < n; ++a)
            for (int b = 0; b < n; ++b)
                if (a != b && rng() % 2) q.push_back({a, b, 0.5 + static_cast<double>(rng() % 80) / 100.0});
        std::shuffle(q.begin(), q.end(), rng);
        // The best product over walks of up to n trades between each pair.
        std::vector<std::vector<double>> best(n, std::vector<double>(n, 0));
        for (int i = 0; i < n; ++i) best[i][i] = 1;
        double top = 0;
        for (int step = 0; step < n; ++step) {
            std::vector<std::vector<double>> next(n, std::vector<double>(n, 0));
            for (int s = 0; s < n; ++s)
                for (const auto& e : q) next[s][e.to] = std::max(next[s][e.to], best[s][e.from] * e.rate);
            best = next;
            for (int s = 0; s < n; ++s) top = std::max(top, best[s][s]);
        }
        if (top > 0.999999 && top < 1.0001) continue;  // borderline inputs aren't allowed
        if (top > 1) check_loop(n, q), ++with;
        else check_none(n, q), ++without;
    }
    CHECK(with > 300 && without > 300);
}

TEST("consistent rates with rounding errors") {
    std::mt19937 rng(51);
    for (int n : {3, 10, 60}) for (int i = 0; i < 20; ++i) check_none(n, consistent(n, rng));
    check_none(280, consistent(280, rng));
}

TEST("280 currencies, every pair quoted, one mispriced") {
    std::mt19937 rng(52);
    Q q = consistent(280, rng, 0.001);
    check_none(280, q);
    q[12'345].rate *= 1.01;
    check_loop(280, q);
}

TEST("the only profitable loop has 400 currencies") {
    constexpr int n = 400;
    Q q;
    for (int i = 0; i < n; ++i) {
        q.push_back({i, (i + 1) % n, std::pow(1.001, 1.0 / n)});
        q.push_back({(i + 1) % n, i, 0.9});
    }
    check_loop(n, q);
}
