#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("one step") {
    const std::vector<double> flat{100, 100}, up{100, 110};
    CHECK_NEAR(hedged_call_pnl(flat, 100, 0.2, 0.25), 3.987761167674492, 1e-8);
    CHECK_NEAR(hedged_call_pnl(up, 100, 0.2, 0.25), -0.8128507739417827, 1e-8);
}

SAMPLE("the hedge is adjusted on the way") {
    const std::vector<double> path{100, 104, 97, 101};
    CHECK_NEAR(hedged_call_pnl(path, 100, 0.2, 0.25), 1.4113443575566684, 1e-8);
}

TEST("far from the strike") {
    // Certain to be exercised: hold one share throughout, so the path doesn't matter.
    const std::vector<double> path{1000, 1100, 900, 1050};
    CHECK_NEAR(hedged_call_pnl(path, 1, 0.2, 0.25), 0, 1e-8);
    CHECK_NEAR(hedged_call_pnl(path, 1e6, 0.2, 0.25), 0, 1e-8);
}

struct Stats { double mean, sd; };
static Stats simulate(double real_vol, int steps, int paths) {
    std::mt19937_64 rng(42);
    std::normal_distribution<double> z;
    const double t = 0.25, dt = t / steps;
    double sum = 0, squares = 0;
    std::vector<double> path(static_cast<std::size_t>(steps) + 1);
    for (int p = 0; p < paths; ++p) {
        path[0] = 100;
        for (std::size_t i = 1; i < path.size(); ++i)
            path[i] = path[i - 1] * std::exp(-0.5 * real_vol * real_vol * dt + real_vol * std::sqrt(dt) * z(rng));
        const double x = hedged_call_pnl(path, 100, 0.2, t);
        sum += x;
        squares += x * x;
    }
    const double mean = sum / paths;
    return {mean, std::sqrt(squares / paths - mean * mean)};
}

TEST("what hedging removes, and what it leaves") {
    const Stats rare = simulate(0.2, 8, 4000), often = simulate(0.2, 128, 4000), wilder = simulate(0.3, 128, 4000);
    jh::metric("spread of P&L, 8 hedges", rare.sd, "");
    jh::metric("spread of P&L, 128 hedges", often.sd, "");
    jh::metric("mean P&L if real volatility is 30%", wilder.mean, "");
    CHECK_NEAR(rare.mean, 0, 0.1);
    CHECK_NEAR(often.mean, 0, 0.05);
    CHECK_NEAR(rare.sd / often.sd, 4, 0.8);
    CHECK_NEAR(wilder.mean, -1.99, 0.15);
}
