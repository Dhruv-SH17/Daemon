#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>
#include <sstream>

namespace {

Fill make(std::string id, std::string account, std::string symbol, Side side, std::int64_t qty, std::int64_t price, std::uint64_t time = 0) {
    return Fill{std::move(id), std::move(account), std::move(symbol), side, qty, price, time};
}

// Sends `n` different fills over `symbols` symbols, and returns the nanoseconds for each.
double ns_per_fill(int n, int symbols) {
    std::vector<Fill> fills;
    std::mt19937 rng(1);
    for (int i = 0; i < n; ++i) {
        fills.push_back(make("E" + std::to_string(i), "ACC" + std::to_string(i % 4), "S" + std::to_string(rng() % static_cast<unsigned>(symbols)),
                             rng() % 2 ? Side::buy : Side::sell, 1 + rng() % 100, 1000 + rng() % 50, static_cast<std::uint64_t>(i)));
    }
    return jh::best_ns(2, [&] {
        PositionKeeper k(1'000'000'000'000);
        for (const Fill& f : fills) k.process(f);
        jh::do_not_optimize(k.gross_exposure());
    }) / n;
}

// The time for each fill should hardly depend on how many came before. Allow for colder caches, but not for more work.
void check_scaling(int small, int large, int symbols_small, int symbols_large) {
    const double before = ns_per_fill(small, symbols_small), after = ns_per_fill(large, symbols_large);
    jh::metric("per fill, " + std::to_string(small) + " fills", before, "ns");
    jh::metric("per fill, " + std::to_string(large) + " fills", after, "ns");
    CHECK_MSG(after < 6 * before, "each fill took " + std::to_string(static_cast<long>(after / before)) + " times as long with " +
                                      std::to_string(large) + " fills as with " + std::to_string(small));
}

}  // namespace

SAMPLE("the example") {
    PositionKeeper k(10'000'000);
    CHECK(k.process("E1|ACC1|MSFT|B|100|41000|1") == Result::applied);
    CHECK(k.process("E2|ACC1|MSFT|S|40|41500|2") == Result::applied);
    CHECK(k.process("E2|ACC1|MSFT|S|40|41500|2") == Result::duplicate);
    CHECK(k.process("E3|ACC1|MSFT|S|0|41500|3") == Result::malformed);
    const Position p = k.position("ACC1", "MSFT");
    CHECK_EQ(p.qty, 60);
    CHECK_EQ(p.realised, 20'000);
    CHECK_EQ(k.gross_exposure(), 60 * 41500);
    CHECK_EQ(k.audit(), "1 E1 ACC1 buy 100 MSFT at 41000, now 100\n2 E2 ACC1 sell 40 MSFT at 41500, now 60\n");
}

SAMPLE("alerts once each time the limit is passed") {
    PositionKeeper k(1000);
    std::vector<std::int64_t> alerts;
    k.on_alert([&](std::int64_t gross) { alerts.push_back(gross); });
    k.process(make("1", "A", "X", Side::buy, 10, 100));
    CHECK_EQ(alerts.size(), 0);
    k.process(make("2", "A", "Y", Side::sell, 1, 50));
    k.process(make("3", "A", "Y", Side::sell, 1, 50));
    k.process(make("4", "A", "X", Side::sell, 10, 100));
    CHECK(!k.over_limit());
    k.process(make("5", "B", "X", Side::sell, 20, 100));
    CHECK_EQ(alerts, (std::vector<std::int64_t>{1050, 2100}));
    CHECK_EQ(k.counters().alerts, 2);
}

TEST("malformed lines change nothing") {
    PositionKeeper k(1'000'000);
    for (const char* line : {"", "E1", "|A|X|B|1|1|1", "E1||X|B|1|1|1", "E1|A||B|1|1|1", "E1|A|X|C|1|1|1", "E1|A|X|B|-1|1|1", "E1|A|X|B|1x|1|1",
                             "E1|A|X|B|1|0|1", "E1|A|X|B|1|1|", "E1|A|X|B|1|1|-1", "E1|A|X|B|1|1|1|", "E1|A|X|B|1|1"})
        CHECK_MSG(k.process(line) == Result::malformed, std::string("should be malformed: ") + line);
    CHECK_EQ(k.counters().malformed, 13);
    CHECK_EQ(k.positions().size(), 0);
    CHECK_EQ(k.audit(), "");
    CHECK(k.process("E1|A|X|B|1|1|1") == Result::applied);
}

TEST("loaded positions count towards the exposure") {
    PositionKeeper k(1000);
    int alerts = 0;
    k.on_alert([&](std::int64_t) { ++alerts; });
    CHECK(k.load_position("A", "X", -5, 100));
    CHECK(!k.load_position("A", "X", 5, 100));
    CHECK(!k.load_position("A", "Y", 0, 100));
    CHECK(!k.load_position("A", "Y", 5, 0));
    CHECK_EQ(k.gross_exposure(), 500);
    CHECK_EQ(k.positions().size(), 1);
    CHECK(k.load_position("B", "X", 6, 100));
    CHECK_EQ(k.gross_exposure(), 1100);
    CHECK_EQ(alerts, 1);
    k.process(make("1", "A", "X", Side::buy, 5, 90));
    CHECK_EQ(k.gross_exposure(), 600);
    CHECK_EQ(k.position("A", "X").realised, 50);
    k.set_exposure_limit(599);
    CHECK_EQ(alerts, 2);
    CHECK(k.over_limit());
}

TEST("the latest 256 fills, oldest first") {
    PositionKeeper k(1'000'000'000);
    for (int i = 0; i < 1000; ++i) {
        k.process(make(std::to_string(i), "A", "X", Side::buy, 1, 1, static_cast<std::uint64_t>(i)));
        const auto recent = k.recent();
        CHECK_EQ(recent.size(), static_cast<std::size_t>(std::min(i + 1, 256)));
        CHECK_EQ(recent.back().time, static_cast<std::uint64_t>(i));
        CHECK_EQ(recent.front().time, static_cast<std::uint64_t>(std::max(0, i - 255)));
    }
}

TEST("a new day") {
    PositionKeeper k(1'000'000);
    k.process(make("1", "A", "X", Side::buy, 10, 100));
    k.process(make("2", "A", "X", Side::sell, 4, 110));
    k.process(make("3", "A", "Y", Side::buy, 3, 7));
    k.process(make("4", "A", "Y", Side::sell, 3, 8));
    k.roll_day();
    CHECK_EQ(k.positions().size(), 1);
    CHECK_EQ(k.gross_exposure(), 660);
    CHECK_EQ(k.account_profit("A"), 0);
    CHECK_EQ(k.audit(), "");
    CHECK_EQ(k.recent().size(), 0);
    CHECK_EQ(k.counters().applied, 0);
    CHECK_MSG(k.process(make("1", "A", "X", Side::sell, 6, 120)) == Result::applied, "ids can be used again on a new day");
    CHECK_EQ(k.account_profit("A"), 60);
    CHECK_EQ(k.gross_exposure(), 0);
}

TEST("the report") {
    PositionKeeper k(1'000'000);
    k.process(make("1", "B", "X", Side::sell, 10, 100));
    k.process(make("2", "A", "X", Side::buy, 2, 50));
    k.process(make("3", "B", "X", Side::buy, 4, 90));
    std::ostringstream out;
    k.write_report(out);
    CHECK_EQ(out.str(), "account,symbol,qty,average,realised,unrealised\nA,X,2,50,0,0\nB,X,-6,100,40,60\ngross exposure,640\n");
    CHECK_EQ(k.accounts(), (std::vector<std::string>{"A", "B"}));
}

TEST("random fills match adding everything up again") {
    std::mt19937 rng(7);
    for (int round = 0; round < 20; ++round) {
        PositionKeeper k(3000);
        std::set<std::string> ids;
        std::map<std::pair<std::string, std::string>, std::int64_t> qty, price, cash;
        std::uint64_t alerts = 0, duplicates = 0;
        int heard = 0;
        bool over = false;
        k.on_fill([&](const Fill& f, const Position& p) {
            ++heard;
            CHECK(p == k.position(f.account, f.symbol));
        });
        for (int i = 0; i < 400; ++i) {
            const Fill f = make(std::to_string(rng() % 500), std::string(1, static_cast<char>('A' + rng() % 3)), std::string(1, static_cast<char>('X' + rng() % 3)),
                                rng() % 2 ? Side::buy : Side::sell, 1 + rng() % 9, 10 + rng() % 20);
            if (!ids.insert(f.exec_id).second) {
                CHECK(k.process(f) == Result::duplicate);
                ++duplicates;
                continue;
            }
            CHECK(k.process(f) == Result::applied);
            const auto key = std::pair(f.account, f.symbol);
            const std::int64_t change = f.side == Side::buy ? f.qty : -f.qty;
            qty[key] += change, price[key] = f.price, cash[key] -= change * f.price;
            std::int64_t gross = 0;
            for (const auto& [at, q] : qty) gross += std::abs(q) * price[at];
            alerts += gross > 3000 && !over, over = gross > 3000;
            CHECK_EQ(k.gross_exposure(), gross);
            CHECK_EQ(k.position(f.account, f.symbol).qty, qty[key]);
            // However the cost is split, realised and unrealised profit add up to the cash plus the value held.
            CHECK_EQ(k.position(f.account, f.symbol).realised + unrealised(k.position(f.account, f.symbol)), cash[key] + qty[key] * price[key]);
        }
        CHECK_EQ(k.counters().alerts, alerts);
        CHECK_EQ(k.counters().duplicates, duplicates);
        CHECK_EQ(static_cast<std::size_t>(heard), ids.size());
    }
}

PERF_TEST("many fills in a few symbols") { check_scaling(1'000, 24'000, 4, 4); }

PERF_TEST("many fills in many symbols") { check_scaling(1'000, 12'000, 100, 3'000); }
