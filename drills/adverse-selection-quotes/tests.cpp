#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>

SAMPLE("the first quotes") {
    MarketMaker m(90, 110, 0.5, 0.3);
    CHECK_NEAR(m.fair(), 100, 1e-5);
    CHECK_NEAR(m.ask(), 103, 1e-5);
    CHECK_NEAR(m.bid(), 97, 1e-5);
}

SAMPLE("a buy moves the fair value to the old ask") {
    MarketMaker m(90, 110, 0.5, 0.3);
    m.on_buy();
    CHECK_NEAR(m.fair(), 103, 1e-5);
    CHECK_NEAR(m.bid(), 100, 1e-5);
    CHECK(m.ask() > 103);
}

TEST("two buys, worked out by hand") {
    MarketMaker m(100, 110, 0.5, 0.2);
    CHECK_NEAR(m.ask(), 106, 1e-5);
    m.on_buy();
    m.on_buy();
    CHECK_NEAR(m.fair(), 100 + 10 * 9.0 / 13, 1e-5);
}

TEST("the spread is narrower when you're nearly sure") {
    MarketMaker unsure(0, 1, 0.5, 0.4), sure(0, 1, 0.98, 0.4);
    CHECK_NEAR(unsure.ask() - unsure.bid(), 0.4, 1e-6);
    CHECK_NEAR(sure.ask(), 0.98 * 0.7 / (0.98 * 0.7 + 0.02 * 0.3), 1e-6);
    CHECK_NEAR(sure.bid(), 0.98 * 0.3 / (0.98 * 0.3 + 0.02 * 0.7), 1e-6);
}

TEST("nobody is informed") {
    MarketMaker m(10, 20, 0.25, 0);
    for (int i = 0; i < 50; ++i) m.on_buy();
    CHECK_NEAR(m.fair(), 12.5, 1e-5);
    CHECK_NEAR(m.ask(), 12.5, 1e-5);
    CHECK_NEAR(m.bid(), 12.5, 1e-5);
}

TEST("thousands of buys, then as many sells") {
    MarketMaker m(90, 110, 0.3, 0.5);
    for (int i = 0; i < 5000; ++i) m.on_buy();
    CHECK_NEAR(m.fair(), 110, 1e-5);
    for (int i = 0; i < 5000; ++i) m.on_sell();
    CHECK_NEAR(m.fair(), 96, 1e-5);
    for (int i = 0; i < 5000; ++i) m.on_sell();
    CHECK_NEAR(m.fair(), 90, 1e-5);
}

TEST("quotes break even over every short sequence of trades") {
    // Follow all 2^10 sequences, with their exact probability in each case.
    const double low = 50, high = 58, p = 0.35, informed = 0.25;
    const double often = informed + (1 - informed) / 2, rarely = (1 - informed) / 2;
    for (unsigned seq = 0; seq < 1024; ++seq) {
        MarketMaker m(low, high, p, informed);
        double if_high = p, if_low = 1 - p;
        for (int i = 0; i < 10; ++i) {
            CHECK_NEAR(m.fair(), (if_high * high + if_low * low) / (if_high + if_low), 1e-6);
            CHECK_NEAR(m.ask(), (if_high * often * high + if_low * rarely * low) / (if_high * often + if_low * rarely), 1e-6);
            CHECK_NEAR(m.bid(), (if_high * rarely * high + if_low * often * low) / (if_high * rarely + if_low * often), 1e-6);
            const bool buy = seq >> i & 1;
            if_high *= buy ? often : rarely;
            if_low *= buy ? rarely : often;
            buy ? m.on_buy() : m.on_sell();
        }
    }
}
