#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

namespace before {  // the starter code, to compare the speed with
class PositionLimits {
public:
    PositionLimits(std::vector<std::int64_t> limits, DebugLog& log) : limits_(std::move(limits)), log_(log) {}

    // Adds the fill, and says whether the position is still within the symbol's limit.
    bool on_fill(const Fill& f) {
        const std::int64_t position = positions_[f.symbol] += f.qty;
        log_.write(describe(f, position));
        return within_limit(f.symbol, position);
    }

    std::int64_t position(std::uint32_t symbol) const {
        const auto it = positions_.find(symbol);
        return it == positions_.end() ? 0 : it->second;
    }

    std::vector<std::int64_t> limits() const { return limits_; }

private:
    static std::string describe(const Fill& f, std::int64_t position) {
        char text[128];
        const int n = std::snprintf(text, sizeof text, "symbol=%u qty=%lld price=%lld position=%lld", f.symbol,
                                    static_cast<long long>(f.qty), static_cast<long long>(f.price), static_cast<long long>(position));
        return std::string(text, static_cast<std::size_t>(n));
    }

    bool within_limit(std::uint32_t symbol, std::int64_t position) const {
        const auto all = limits();
        return position <= all[symbol] && -position <= all[symbol];
    }

    std::map<std::uint32_t, std::int64_t> positions_;
    std::vector<std::int64_t> limits_;
    DebugLog& log_;
};
}  // namespace before

static std::vector<Fill> random_fills(std::size_t n, std::uint32_t symbols) {
    std::mt19937 rng(7);
    std::vector<Fill> fills(n);
    for (Fill& f : fills) f = {static_cast<std::uint32_t>(rng() % symbols), static_cast<std::int64_t>(rng() % 201) - 100, 10'000 + static_cast<std::int64_t>(rng() % 500)};
    return fills;
}

SAMPLE("the example") {
    DebugLog log;
    PositionLimits p({100, 50}, log);
    CHECK(p.on_fill({1, 40, 2500}));
    CHECK(!p.on_fill({1, 20, 2501}));
    CHECK(p.on_fill({1, -110, 2499}));
    CHECK(!p.on_fill({1, -1, 2499}));
    CHECK_EQ(p.position(1), std::int64_t{-51});
    CHECK_EQ(p.position(0), std::int64_t{0});
    CHECK_EQ(log.lines().size(), std::size_t{0});
}

SAMPLE("debug lines are the same, and can be switched on and off") {
    DebugLog log;
    PositionLimits p({100, 50}, log);
    p.on_fill({0, 5, 2500});
    log.enable(true);
    p.on_fill({0, -12, 2501});
    p.on_fill({1, 3, 99});
    log.enable(false);
    p.on_fill({1, 4, 98});
    CHECK_EQ(log.lines(), (std::vector<std::string>{"symbol=0 qty=-12 price=2501 position=-7", "symbol=1 qty=3 price=99 position=3"}));
}

TEST("limits() still returns every limit") {
    DebugLog log;
    const PositionLimits p({7, 8, 9}, log);
    CHECK_EQ(p.limits(), (std::vector<std::int64_t>{7, 8, 9}));
}

TEST("random fills give the same answers and lines as before") {
    DebugLog log, old_log;
    const std::vector<std::int64_t> limits(20, 150);
    PositionLimits p(limits, log);
    before::PositionLimits old(limits, old_log);
    int n = 0;
    for (const Fill& f : random_fills(20'000, 20)) {
        if (++n % 1000 == 0) log.enable(!log.enabled()), old_log.enable(!old_log.enabled());
        CHECK_EQ(p.on_fill(f), old.on_fill(f));
        CHECK_EQ(p.position(f.symbol), old.position(f.symbol));
    }
    CHECK_EQ(log.lines(), old_log.lines());
}

template <class Tracker> static double time_per_fill(const std::vector<Fill>& fills, int reps) {
    DebugLog log;
    Tracker p(std::vector<std::int64_t>(2000, 1000), log);
    return jh::best_ns(reps, [&] {
        int inside = 0;
        for (const Fill& f : fills) inside += p.on_fill(f);
        jh::do_not_optimize(inside);
    }) / static_cast<double>(fills.size());
}

PERF_TEST("at least 4 times as fast as before, with the log off") {
    const auto fills = random_fills(50'000, 50);
    const double slow = time_per_fill<before::PositionLimits>(fills, 5), mine = time_per_fill<PositionLimits>(fills, 9);
    jh::metric("before", slow, "ns a fill");
    jh::metric("yours", mine, "ns a fill");
    jh::metric("speed-up", slow / mine, "x");
    CHECK_MSG(slow >= 4 * mine, "less than 4 times as fast. Measure again: what's the most expensive part now?");
}
