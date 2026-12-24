#include "solution.hpp"
#include "harness.hpp"
#include <random>
using O = std::optional<std::int64_t>;
namespace {
void expect(const PnlLog& log, O latest, O lowest) {
    const auto text = [](O v) { return v ? std::to_string(*v) : std::string("nullopt"); };
    CHECK_EQ(text(log.latest()), text(latest));
    CHECK_EQ(text(log.lowest()), text(lowest));
}
}  // namespace

SAMPLE("the example") {
    PnlLog log;
    log.record(5);
    log.record(-3);
    log.record(4);
    expect(log, 4, -3);
    CHECK(log.undo());
    CHECK(log.undo());
    expect(log, 5, 5);
}

SAMPLE("an empty log") {
    PnlLog log;
    expect(log, std::nullopt, std::nullopt);
    CHECK(!log.undo());
    log.record(1);
    CHECK(log.undo());
    expect(log, std::nullopt, std::nullopt);
}

TEST("two equal lows need two undos") {
    PnlLog log;
    for (int v : {7, 2, 2}) log.record(v);
    CHECK(log.undo());
    expect(log, 2, 2);
    CHECK(log.undo());
    expect(log, 7, 7);
}

TEST("random operations match a plain vector") {
    std::mt19937 rng(14);
    PnlLog log;
    std::vector<std::int64_t> v;
    for (int i = 0; i < 20'000; ++i) {
        if (rng() % 9 < 4) {
            CHECK_EQ(log.undo(), !v.empty());
            if (!v.empty()) v.pop_back();
        } else {
            v.push_back(static_cast<int>(rng() % 50) - 25);
            log.record(v.back());
        }
        if (v.empty()) expect(log, std::nullopt, std::nullopt);
        else expect(log, v.back(), *std::min_element(v.begin(), v.end()));
    }
}

TEST("200,000 marks, asking for the low each time") {
    PnlLog log;
    for (int i = 0; i < 200'000; ++i) {
        log.record(i);
        CHECK_EQ(log.lowest().value(), 0);
    }
    for (int i = 200'000; i-- > 1;) {
        CHECK(log.undo());
        CHECK_EQ(log.lowest().value(), 0);
    }
}
