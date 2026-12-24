#include "solution.hpp"
#include "harness.hpp"
#include "exchange.hpp"
#include "feed_handler.hpp"
#include "order_books.hpp"
#include <cmath>
#include <map>
#include <random>

static std::string text(const Quotes& q) {
    const auto one = [](const char* side, const Quote& x) {
        return std::string(side) + " " + (x == Quote{} ? "none" : std::to_string(x.price) + " x " + std::to_string(x.qty));
    };
    return one("bid", q.bid) + ", " + one("ask", q.ask);
}
#define CHECK_QUOTES(got, want) CHECK_EQ(text(got), std::string(want))
static Bbo bbo(Price bid, std::int64_t bid_qty, Price ask, std::int64_t ask_qty) { return {bid, ask, bid_qty, ask_qty}; }

SAMPLE("the example") {
    Strategy s(1, {});
    const Bbo best = bbo(100, 30, 104, 10);
    CHECK_QUOTES(s.quote(0, best, true), "bid 101 x 10, ask 105 x 10");
    s.on_fill(0, Side::buy, 101, 45);
    CHECK_EQ(s.position(0), 45);
    CHECK_QUOTES(s.quote(0, best, true), "bid 101 x 5, ask 105 x 10");
    CHECK_QUOTES(s.quote(0, bbo(110, 30, 114, 10), true), "bid 110 x 5, ask 114 x 10");
}

SAMPLE("no quotes without a book to trust") {
    Strategy s(1, {});
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 104, 5), false), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(0, 0, 104, 5), true), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 0, 0), true), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(104, 5, 104, 5), true), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(105, 5, 104, 5), true), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 104, 5), true), "bid 100 x 10, ask 104 x 10");
}

SAMPLE("profit counts cash and the open position") {
    Strategy s(2, {});
    s.on_fill(1, Side::buy, 100, 10);
    s.on_fill(1, Side::sell, 103, 4);
    CHECK_EQ(s.position(1), 6);
    CHECK_NEAR(s.pnl(1, 101.5), -1000 + 412 + 6 * 101.5, 1e-9);
    CHECK_EQ(s.position(0), 0);
    CHECK_NEAR(s.pnl(0, 101.5), 0, 1e-9);
}

TEST("prices round away from the centre, below zero too") {
    const QuoteParams p{.half_spread = 1.25, .skew_per_lot = 0, .size = 1, .max_position = 5, .tolerance = 0};
    Strategy s(1, p);
    CHECK_QUOTES(s.quote(0, bbo(10, 1, 15, 1), true), "bid 11 x 1, ask 14 x 1");      // 11.25 and 13.75
    CHECK_QUOTES(s.quote(0, bbo(-15, 1, -10, 1), true), "bid -14 x 1, ask -11 x 1");  // -13.75 and -11.25
    CHECK_QUOTES(s.quote(0, bbo(-2, 1, 3, 1), true), "bid -1 x 1, ask 2 x 1");        // -0.75 and 1.75
    const QuoteParams whole{.half_spread = 2, .skew_per_lot = 0, .size = 1, .max_position = 5, .tolerance = 0};
    Strategy t(1, whole);
    CHECK_QUOTES(t.quote(0, bbo(10, 1, 16, 1), true), "bid 11 x 1, ask 15 x 1");      // already whole
}

TEST("the fair price leans away from the larger side") {
    const QuoteParams p{.half_spread = 1.5, .skew_per_lot = 0, .size = 1, .max_position = 5, .tolerance = 0};
    Strategy s(1, p);
    CHECK_QUOTES(s.quote(0, bbo(100, 90, 120, 10), true), "bid 116 x 1, ask 120 x 1");  // 118
    CHECK_QUOTES(s.quote(0, bbo(100, 10, 120, 90), true), "bid 100 x 1, ask 104 x 1");  // 102
    CHECK_QUOTES(s.quote(0, bbo(1000, 6'000'000'000, 1020, 2'000'000'000), true), "bid 1013 x 1, ask 1017 x 1");  // 1015
}

TEST("a position moves both quotes") {
    const QuoteParams p{.half_spread = 1.5, .skew_per_lot = 0.5, .size = 1, .max_position = 50, .tolerance = 0};
    Strategy s(2, p);
    const Bbo best = bbo(90, 5, 110, 5);
    CHECK_QUOTES(s.quote(0, best, true), "bid 98 x 1, ask 102 x 1");
    s.on_fill(0, Side::buy, 98, 8);
    CHECK_QUOTES(s.quote(0, best, true), "bid 94 x 1, ask 98 x 1");
    s.on_fill(0, Side::sell, 98, 16);
    CHECK_EQ(s.position(0), -8);
    CHECK_QUOTES(s.quote(0, best, true), "bid 102 x 1, ask 106 x 1");
    CHECK_QUOTES(s.quote(1, best, true), "bid 98 x 1, ask 102 x 1");
}

TEST("small changes don't move a quote, and each side is separate") {
    const QuoteParams p{.half_spread = 3.25, .skew_per_lot = 0, .size = 1, .max_position = 5, .tolerance = 2};
    Strategy s(1, p);
    CHECK_QUOTES(s.quote(0, bbo(90, 1, 110, 1), true), "bid 96 x 1, ask 104 x 1");  // centre 100
    CHECK_QUOTES(s.quote(0, bbo(92, 1, 112, 1), true), "bid 96 x 1, ask 104 x 1");  // 98 and 106 are within 2
    CHECK_QUOTES(s.quote(0, bbo(93, 1, 112, 1), true), "bid 99 x 1, ask 104 x 1");  // 99 and 106
    CHECK_QUOTES(s.quote(0, bbo(90, 1, 111, 1), true), "bid 99 x 1, ask 104 x 1");  // 97 and 104
    CHECK_QUOTES(s.quote(0, bbo(80, 1, 111, 1), true), "bid 92 x 1, ask 99 x 1");
}

TEST("the comparison is with the last quote, not the last calculation") {
    const QuoteParams p{.half_spread = 2.25, .skew_per_lot = 0, .size = 1, .max_position = 5, .tolerance = 2};
    Strategy s(1, p);
    CHECK_QUOTES(s.quote(0, bbo(90, 1, 110, 1), true), "bid 97 x 1, ask 103 x 1");
    CHECK_QUOTES(s.quote(0, bbo(92, 1, 112, 1), true), "bid 97 x 1, ask 103 x 1");
    CHECK_QUOTES(s.quote(0, bbo(94, 1, 114, 1), true), "bid 101 x 1, ask 107 x 1");
}

TEST("quotes never cross the market") {
    const QuoteParams p{.half_spread = 1.5, .skew_per_lot = 1, .size = 5, .max_position = 50, .tolerance = 1};
    Strategy s(1, p);
    const Bbo best = bbo(100, 5, 102, 5);
    s.on_fill(0, Side::sell, 101, 20);
    CHECK_QUOTES(s.quote(0, best, true), "bid 101 x 5, ask 123 x 5");  // it wanted to bid 119
    s.on_fill(0, Side::buy, 101, 40);
    CHECK_QUOTES(s.quote(0, best, true), "bid 79 x 5, ask 101 x 5");   // it wanted to offer at 83
    s.on_fill(0, Side::sell, 101, 20);
    CHECK_QUOTES(s.quote(0, best, true), "bid 99 x 5, ask 103 x 5");
}

TEST("a kept price still can't cross the market") {
    const QuoteParams p{.half_spread = 3.5, .skew_per_lot = 1, .size = 5, .max_position = 50, .tolerance = 3};
    Strategy s(1, p);
    s.on_fill(0, Side::sell, 100, 4);
    CHECK_QUOTES(s.quote(0, bbo(100, 1, 110, 1), true), "bid 105 x 5, ask 113 x 5");
    CHECK_QUOTES(s.quote(0, bbo(100, 1, 105, 1), true), "bid 104 x 5, ask 113 x 5");  // it would have kept 105
}

TEST("quantities keep to the position limit") {
    const QuoteParams p{.half_spread = 1.5, .skew_per_lot = 0, .size = 10, .max_position = 25, .tolerance = 1};
    Strategy s(1, p);
    const Bbo best = bbo(100, 5, 104, 5);
    s.on_fill(0, Side::buy, 100, 18);
    CHECK_QUOTES(s.quote(0, best, true), "bid 100 x 7, ask 104 x 10");
    s.on_fill(0, Side::buy, 100, 7);
    CHECK_QUOTES(s.quote(0, best, true), "bid none, ask 104 x 10");
    s.on_fill(0, Side::buy, 100, 30);  // past the limit
    CHECK_QUOTES(s.quote(0, best, true), "bid none, ask 104 x 10");
    s.on_fill(0, Side::sell, 100, 77);
    CHECK_EQ(s.position(0), -22);
    CHECK_QUOTES(s.quote(0, best, true), "bid 100 x 10, ask 104 x 3");
    s.on_fill(0, Side::sell, 100, 2'000'000'000);
    s.on_fill(0, Side::sell, 100, 2'000'000'000);
    CHECK_EQ(s.position(0), -4'000'000'022);
    CHECK_QUOTES(s.quote(0, best, true), "bid 100 x 10, ask none");
}

TEST("a quote that was taken away leaves no price to keep") {
    const QuoteParams p{.half_spread = 1.5, .skew_per_lot = 0, .size = 10, .max_position = 10, .tolerance = 1};
    Strategy s(1, p);
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 104, 5), true), "bid 100 x 10, ask 104 x 10");
    CHECK_QUOTES(s.quote(0, bbo(101, 5, 105, 5), true), "bid 100 x 10, ask 104 x 10");
    CHECK_QUOTES(s.quote(0, bbo(101, 5, 105, 5), false), "bid none, ask none");
    CHECK_QUOTES(s.quote(0, bbo(101, 5, 105, 5), true), "bid 101 x 10, ask 105 x 10");
    s.on_fill(0, Side::buy, 101, 10);
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 104, 5), true), "bid none, ask 105 x 10");
    s.on_fill(0, Side::sell, 105, 10);
    CHECK_QUOTES(s.quote(0, bbo(100, 5, 104, 5), true), "bid 100 x 10, ask 105 x 10");
    Strategy zero(1, p);  // no bid isn't the same as a bid at 0
    zero.on_fill(0, Side::buy, 0, 10);
    CHECK_QUOTES(zero.quote(0, bbo(0, 5, 5, 5), true), "bid none, ask 4 x 10");
    zero.on_fill(0, Side::sell, 0, 10);
    CHECK_QUOTES(zero.quote(0, bbo(0, 5, 5, 5), true), "bid 1 x 10, ask 4 x 10");
}

TEST("profit in large amounts") {
    Strategy s(1, {});
    s.on_fill(0, Side::buy, 3'000'000, 2'000'000);
    s.on_fill(0, Side::sell, 3'000'001, 1'999'999);
    CHECK_NEAR(s.pnl(0, 3'000'005), 1'999'999.0 + 5, 1e-2);
    s.on_fill(0, Side::sell, -7, 1);
    CHECK_NEAR(s.pnl(0, 12345), 1'999'999.0 - 3'000'007, 1e-2);
}

TEST("random markets match the rules written out one by one") {
    std::mt19937 rng(1);
    const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    for (int round = 0; round < 40; ++round) {
        QuoteParams p;
        p.tolerance = pick(4), p.half_spread = static_cast<double>(p.tolerance) + 0.137 + 0.311 * pick(8);
        p.skew_per_lot = 0.0173 * pick(20), p.size = pick(12), p.max_position = pick(40);
        Strategy s(2, p);
        struct { std::int64_t position = 0; Quotes last; } model[2];
        Price middle = pick(200) - 100;
        for (int step = 0; step < 1000; ++step) {
            const auto i = static_cast<Instrument>(pick(2));
            auto& m = model[i];
            if (pick(5) == 0) {
                const Side side = pick(2) ? Side::buy : Side::sell;
                const Qty qty = 1 + pick(15);
                s.on_fill(i, side, middle, qty);
                m.position += side == Side::buy ? qty : -qty;
                CHECK_EQ(s.position(i), m.position);
                continue;
            }
            middle += pick(5) - 2;
            const Bbo b = bbo(middle - pick(6), pick(20), middle + pick(6), pick(20));
            const bool valid = pick(20) != 0;
            Quotes want;
            if (valid && b.bid_qty > 0 && b.ask_qty > 0 && b.bid < b.ask) {
                const double fair = static_cast<double>(b.bid * b.ask_qty + b.ask * b.bid_qty) / static_cast<double>(b.bid_qty + b.ask_qty);
                const double centre = fair - p.skew_per_lot * static_cast<double>(m.position);
                const double low = centre - p.half_spread, high = centre + p.half_spread;
                // Skip prices so near a whole number that the order of the arithmetic could matter.
                if (std::abs(low - std::round(low)) < 1e-7 || std::abs(high - std::round(high)) < 1e-7) continue;
                want.bid.price = static_cast<Price>(std::floor(low)), want.ask.price = static_cast<Price>(std::ceil(high));
                if (m.last.bid.qty > 0 && std::abs(want.bid.price - m.last.bid.price) <= p.tolerance) want.bid.price = m.last.bid.price;
                if (m.last.ask.qty > 0 && std::abs(want.ask.price - m.last.ask.price) <= p.tolerance) want.ask.price = m.last.ask.price;
                if (want.bid.price >= b.ask) want.bid.price = b.ask - 1;
                if (want.ask.price <= b.bid) want.ask.price = b.bid + 1;
                const std::int64_t buy = p.max_position - m.position, sell = p.max_position + m.position;
                want.bid.qty = static_cast<Qty>(std::max<std::int64_t>(0, std::min<std::int64_t>(buy, p.size)));
                want.ask.qty = static_cast<Qty>(std::max<std::int64_t>(0, std::min<std::int64_t>(sell, p.size)));
                if (want.bid.qty == 0) want.bid.price = 0;
                if (want.ask.qty == 0) want.ask.price = 0;
            }
            const Quotes got = s.quote(i, b, valid);
            CHECK_MSG(got == want, "round " + std::to_string(round) + ", step " + std::to_string(step) + ": expected " + text(want) + ", got " + text(got));
            m.last = want;
        }
    }
}

struct Market {
    Books books;
    template <class M> void on(const M& m) { books.on(m); }
    void on_gap() { books.invalidate(); }
};

TEST("trades on the simulated exchange") {
    for (unsigned seed = 1; seed <= 4; ++seed) {
        SimExchange exchange(seed, 2);
        Market market{Books(2)};
        FeedHandler<Market> feed(market);
        Strategy s(2, {});
        std::map<std::uint64_t, NewOrder> sent;
        std::uint64_t id = 0, fills = 0, quoted = 0, moved = 0;
        Quotes last[2];
        const auto handle_events = [&] {
            for (; !exchange.events.empty(); exchange.events.pop_front()) {
                CHECK_MSG(!std::holds_alternative<Rejected>(exchange.events.front()), "a quote would have traded at once");
                if (const auto* f = std::get_if<Filled>(&exchange.events.front())) {
                    const NewOrder& o = sent.at(f->id);
                    s.on_fill(o.instrument, o.side, f->price, f->qty), ++fills;
                }
            }
        };
        for (std::uint64_t n = 1; n <= 5000; ++n) {
            feed.on_packet(exchange.next_packet(n));
            handle_events();
            const auto resting = exchange.resting();  // cancel everything, then send the new quotes
            for (const auto& [old, o] : resting) exchange.send(CancelOrder{old});
            handle_events();
            for (Instrument i = 0; i < 2; ++i) {
                const Quotes q = s.quote(i, market.books.bbo(i), market.books.valid(i));
                const auto send = [&](Side side, const Quote& x) {
                    if (x.qty == 0) return;
                    const NewOrder o{++id, i, side, x.price, x.qty};
                    sent[id] = o, exchange.send(o);
                };
                send(Side::buy, q.bid), send(Side::sell, q.ask);
                if (q.bid.qty > 0 && last[i].bid.qty > 0) ++quoted, moved += q.bid.price != last[i].bid.price;
                last[i] = q;
            }
            handle_events();
            for (Instrument i = 0; i < 2; ++i) {
                CHECK_EQ(s.position(i), exchange.position(i));
                CHECK_NEAR(s.pnl(i, 0), static_cast<double>(exchange.cash(i)), 1e-6);
                CHECK_MSG(std::abs(s.position(i)) <= 50, "the position went past the limit: " + std::to_string(s.position(i)));
            }
        }
        CHECK_MSG(fills > 50, "only " + std::to_string(fills) + " fills");
        CHECK_MSG(moved * 2 < quoted, "the bid moved " + std::to_string(moved) + " times in " + std::to_string(quoted));
    }
}
