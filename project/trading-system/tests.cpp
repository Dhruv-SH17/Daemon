#include "solution.hpp"
#include "exchange.hpp"
#include "harness.hpp"

namespace {

using Bytes = std::vector<std::byte>;

struct Wire {
    std::vector<NewOrder> orders;
    std::vector<std::uint64_t> cancels;
    void send(const NewOrder& o) { orders.push_back(o); }
    void send(const CancelOrder& c) { cancels.push_back(c.id); }

    // The latest order on one side.
    const NewOrder& last(Side side, Instrument i = 0) const {
        for (std::size_t n = orders.size(); n-- > 0;)
            if (orders[n].side == side && orders[n].instrument == i) return orders[n];
        jh::fail(0, "no order was sent on that side");
    }
};

AddOrder add(Instrument i, std::uint64_t id, Side side, Qty qty, Price price) { return {i, 0, id, side, qty, price}; }

// A bid of 10 at 100 and an offer of 10 at 104, which the default parameters quote at 100 and 104.
Bytes two_sides(std::uint64_t seq, Instrument i = 0) {
    const std::uint64_t id = 1000 * seq;
    return PacketWriter(seq).add(add(i, id, Side::buy, 10, 100)).add(add(i, id + 1, Side::sell, 10, 104)).bytes();
}
Bytes refresh(std::uint64_t seq, Instrument i = 0) {
    const std::uint64_t id = 1000 * seq;
    return PacketWriter(seq).add(RefreshBegin{i, 0}).add(add(i, id, Side::buy, 10, 100)).add(add(i, id + 1, Side::sell, 10, 104)).add(RefreshEnd{i, 0}).bytes();
}
Bytes empty(std::uint64_t seq) { return PacketWriter(seq).bytes(); }

struct Fixture {
    Wire wire;
    TradingSystem<Wire> system;
    explicit Fixture(std::size_t instruments = 1, Limits limits = {}) : system(wire, instruments, {}, limits) {}
};

}  // namespace

SAMPLE("the example: quotes, and quotes again after a fill") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    CHECK_EQ(f.wire.orders.size(), 2);
    const NewOrder buy = f.wire.last(Side::buy), sell = f.wire.last(Side::sell);
    CHECK_EQ(buy.price, 100);
    CHECK_EQ(buy.qty, 10);
    CHECK_EQ(sell.price, 104);
    CHECK_EQ(sell.qty, 10);
    f.system.on_order_event(Filled{buy.id, 100, 10}, 1);
    CHECK_EQ(f.system.orders().position(0), 10);
    CHECK_EQ(f.system.strategy().position(0), 10);
    CHECK_NEAR(f.system.strategy().pnl(0, 0), -1000, 0);
    CHECK_EQ(f.wire.orders.size(), 3);
    CHECK_EQ(f.wire.last(Side::buy).price, 100);
    CHECK_EQ(f.wire.cancels.size(), 0);
}

SAMPLE("a gap withdraws the quotes once the time is up") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    f.system.on_packet(empty(3), 1000);  // 2 is missing
    f.system.on_timer(1'000'999);
    CHECK_EQ(f.wire.cancels.size(), 0);
    f.system.on_timer(1'001'000);
    CHECK_EQ(f.wire.cancels.size(), 2);
    CHECK(!f.system.books().valid(0));
    CHECK_EQ(f.system.feed_stats().lost, 1);
    f.system.on_packet(refresh(4), 1'002'000);
    CHECK(f.system.books().valid(0));
    CHECK_EQ(f.wire.orders.size(), 2);  // the old orders haven't gone yet
    f.system.on_order_event(Cancelled{f.wire.orders[0].id}, 1'003'000);
    f.system.on_order_event(Cancelled{f.wire.orders[1].id}, 1'003'000);
    CHECK_EQ(f.wire.orders.size(), 4);
}

TEST("nothing is quoted from one side of a book") {
    Fixture f;
    f.system.on_packet(PacketWriter(1).add(add(0, 1, Side::buy, 10, 100)).bytes(), 0);
    f.system.on_timer(1);
    CHECK_EQ(f.wire.orders.size(), 0);
    f.system.on_packet(PacketWriter(2).add(add(0, 2, Side::sell, 10, 104)).bytes(), 2);
    CHECK_EQ(f.wire.orders.size(), 2);
}

TEST("quotes come from the book after the whole packet") {
    Fixture f;
    f.system.on_packet(PacketWriter(1).add(add(0, 1, Side::buy, 10, 100)).add(add(0, 2, Side::sell, 10, 104))
                           .add(add(0, 3, Side::sell, 10, 114)).add(Delete{0, 0, 2}).add(add(0, 4, Side::buy, 10, 110)).bytes(), 0);
    CHECK_EQ(f.wire.orders.size(), 2);
    CHECK_EQ(f.wire.last(Side::buy).price, 110);  // the fair price is 112
    CHECK_EQ(f.wire.last(Side::sell).price, 114);
    CHECK_EQ(f.wire.cancels.size(), 0);
}

TEST("a refresh inside one packet doesn't withdraw the quotes") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    f.system.on_packet(refresh(2), 1);
    CHECK_EQ(f.wire.orders.size(), 2);
    CHECK_EQ(f.wire.cancels.size(), 0);
}

TEST("packets released together are all used") {
    Fixture f;
    f.system.on_packet(PacketWriter(2).add(add(0, 2, Side::sell, 10, 104)).bytes(), 0);
    CHECK_EQ(f.system.books().orders(), 0);
    f.system.on_packet(PacketWriter(1).add(add(0, 1, Side::buy, 10, 100)).bytes(), 1);
    CHECK_EQ(f.wire.orders.size(), 2);
    f.system.on_packet(two_sides(1), 2);
    CHECK_EQ(f.system.feed_stats().duplicates, 1);
    CHECK_EQ(f.system.feed_stats().delivered, 2);
}

TEST("later packets don't restart the clock, and packets check it too") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    f.system.on_packet(empty(3), 1000);
    f.system.on_packet(empty(4), 900'000);
    f.system.on_packet(empty(4), 1'000'999);
    CHECK_EQ(f.system.feed_stats().lost, 0);
    f.system.on_packet(empty(5), 1'001'000);
    CHECK_EQ(f.system.feed_stats().lost, 1);
    CHECK_EQ(f.system.feed_stats().delivered, 4);
    CHECK_EQ(f.wire.cancels.size(), 2);
}

TEST("the clock can start at a time of 0") {
    Fixture f;
    f.system.on_packet(empty(2), 0);
    f.system.on_timer(999'999);
    CHECK_EQ(f.system.feed_stats().lost, 0);
    f.system.on_timer(1'000'000);
    CHECK_EQ(f.system.feed_stats().lost, 1);
}

TEST("a missing packet is still used if it arrives before you give up") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    f.system.on_packet(empty(3), 1000);
    f.system.on_packet(empty(2), 5'000'000);  // very late, but nothing has been called since
    CHECK_EQ(f.system.feed_stats().lost, 0);
    CHECK(f.system.books().valid(0));
    f.system.on_timer(9'000'000);
    f.system.on_packet(empty(5), 20'000'000);  // a new gap has its own clock
    f.system.on_timer(20'999'999);
    CHECK_EQ(f.system.feed_stats().lost, 0);
    f.system.on_timer(21'000'000);
    CHECK_EQ(f.system.feed_stats().lost, 1);
}

TEST("a second gap gets its own full time") {
    {
        Fixture f;  // 1, 3 and 5 arrive
        f.system.on_packet(empty(1), 0);
        f.system.on_packet(empty(3), 1000);
        f.system.on_packet(empty(5), 1000);
        f.system.on_timer(1'500'000);
        CHECK_EQ(f.system.feed_stats().lost, 1);
        f.system.on_timer(2'499'999);
        CHECK_EQ(f.system.feed_stats().lost, 1);
        f.system.on_timer(2'500'000);
        CHECK_EQ(f.system.feed_stats().lost, 2);
        CHECK_EQ(f.system.feed_stats().delivered, 3);
    }
    Fixture f;  // the first gap is repaired, which leaves the second
    f.system.on_packet(empty(1), 0);
    f.system.on_packet(empty(3), 1000);
    f.system.on_packet(empty(5), 1000);
    f.system.on_packet(empty(2), 900'000);
    f.system.on_timer(1'899'999);
    CHECK_EQ(f.system.feed_stats().lost, 0);
    f.system.on_timer(1'900'000);
    CHECK_EQ(f.system.feed_stats().lost, 1);
}

TEST("a gap makes every instrument due") {
    Fixture f(3);
    for (Instrument i = 0; i < 3; ++i) f.system.on_packet(two_sides(1u + i, i), 0);
    CHECK_EQ(f.wire.orders.size(), 6);
    f.system.on_packet(empty(5), 1);
    f.system.on_timer(1'000'001);
    CHECK_EQ(f.wire.cancels.size(), 6);
    f.system.on_packet(refresh(6, 1), 1'000'002);
    CHECK(!f.system.books().valid(0));
    CHECK(f.system.books().valid(1));
}

TEST("after a long outage, the first packet withdraws the quotes at once") {
    for (const bool waiting : {false, true}) {
        Fixture f(2);
        f.system.on_packet(two_sides(1, 0), 0);
        f.system.on_packet(two_sides(2, 1), 0);
        if (waiting) f.system.on_packet(empty(4), 10);  // the gap clock is already running
        f.system.on_packet(empty(400), 20);
        CHECK_EQ(f.wire.cancels.size(), 4);
        CHECK(!f.system.books().valid(0));
        CHECK(!f.system.books().valid(1));
        for (std::size_t n = 0; n < 4; ++n) f.system.on_order_event(Cancelled{f.wire.orders[n].id}, 30);
        f.system.on_packet(two_sides(401, 0), 40);  // the book isn't complete
        CHECK_EQ(f.wire.orders.size(), 4);
        f.system.on_packet(refresh(402, 0), 50);
        CHECK_EQ(f.wire.orders.size(), 6);
        CHECK_EQ(f.wire.last(Side::buy, 0).price, 100);
        CHECK(!f.system.books().valid(1));
        const auto lost = f.system.feed_stats().lost;
        f.system.on_timer(5'000'000);  // the old clock must not go off
        CHECK_EQ(f.system.feed_stats().lost, lost);
        f.system.on_packet(empty(404), 5'000'000);
        f.system.on_timer(5'999'999);
        CHECK_EQ(f.system.feed_stats().lost, lost);
        CHECK(f.system.books().valid(0));
    }
}

TEST("a rejected order waits for the best prices to change") {
    Fixture f(2);
    f.system.on_packet(two_sides(1), 0);
    f.system.on_order_event(Rejected{f.wire.last(Side::buy).id}, 1);
    f.system.on_timer(2);
    f.system.on_packet(empty(2), 3);
    f.system.on_packet(PacketWriter(3).add(add(0, 50, Side::buy, 5, 90)).bytes(), 4);  // behind the best bid
    f.system.on_packet(two_sides(4, 1), 5);                                             // the other instrument
    CHECK_EQ(f.wire.orders.size(), 4);
    f.system.on_packet(PacketWriter(5).add(add(0, 51, Side::buy, 5, 100)).bytes(), 6);
    CHECK_EQ(f.wire.orders.size(), 5);
    CHECK_EQ(f.wire.last(Side::buy).price, 100);
}

TEST("blocked orders aren't retried by the timer") {
    Fixture f(1, Limits{.max_order = 5});
    f.system.on_packet(two_sides(1), 0);
    CHECK_EQ(f.system.orders().blocked(), 2);
    for (std::uint64_t t = 1; t < 100; ++t) f.system.on_timer(t);
    CHECK_EQ(f.system.orders().blocked(), 2);
}

TEST("a part fill updates both positions, and a wrong one reaches neither") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    const std::uint64_t id = f.wire.last(Side::sell).id;
    f.system.on_order_event(Filled{id, 104, 3}, 1);
    CHECK_EQ(f.system.strategy().position(0), -3);
    CHECK_NEAR(f.system.strategy().pnl(0, 0), 312, 0);
    CHECK_EQ(f.wire.orders.size(), 2);
    f.system.on_order_event(Filled{id, 104, 8}, 2);  // only 7 are open
    CHECK(f.system.orders().halted());
    CHECK_EQ(f.system.orders().position(0), -3);
    CHECK_EQ(f.system.strategy().position(0), -3);
    CHECK_EQ(f.wire.cancels.size(), 2);
}

TEST("halt cancels everything and stops new orders") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    f.system.halt();
    CHECK(f.system.orders().halted());
    CHECK_EQ(f.wire.cancels.size(), 2);
    f.system.on_order_event(Cancelled{f.wire.orders[0].id}, 1);
    f.system.on_order_event(Cancelled{f.wire.orders[1].id}, 1);
    f.system.on_packet(PacketWriter(2).add(add(0, 9, Side::buy, 5, 102)).bytes(), 2);
    CHECK_EQ(f.wire.orders.size(), 2);
    CHECK_EQ(f.system.books().bbo(0).bid, 102);  // the book is still kept up to date
}

TEST("damaged packets and unknown instruments do no harm") {
    Fixture f;
    f.system.on_packet(two_sides(1), 0);
    Bytes cut = two_sides(2);
    cut.pop_back();
    f.system.on_packet(cut, 1);
    f.system.on_packet({}, 1);
    CHECK_EQ(f.system.feed_stats().malformed, 2);
    f.system.on_packet(two_sides(2, 7), 2);
    f.system.on_packet(refresh(3, 7), 3);
    CHECK_EQ(f.wire.orders.size(), 2);
    CHECK_EQ(f.system.feed_stats().delivered, 3);
}

namespace {

// Trades against a random market. Both feed lines lose 2% of packets, and the second is often late.
struct Session {
    SimExchange exchange;
    TradingSystem<SimExchange> system{exchange, 3, {}, {}};
    std::mt19937 rng;
    Bytes late;
    std::uint64_t now = 0, fills = 0;

    explicit Session(unsigned seed) : exchange(seed, 3), rng(seed * 7) {}

    void replies() {
        while (!exchange.events.empty()) {
            const OrderEvent e = exchange.events.front();
            exchange.events.pop_front();
            fills += std::holds_alternative<Filled>(e);
            system.on_order_event(e, now);
        }
        CHECK(!system.orders().halted());
        for (Instrument i = 0; i < 3; ++i) {
            CHECK_EQ(system.orders().position(i), exchange.position(i));
            CHECK_EQ(system.strategy().position(i), exchange.position(i));
            CHECK_NEAR(system.strategy().pnl(i, 0), static_cast<double>(exchange.cash(i)), 0);
            CHECK(std::abs(exchange.position(i)) <= 50);
        }
    }
    void step() {
        now += 20'000;
        const Bytes p = exchange.next_packet(now);
        const bool first = rng() % 50 != 0, second = rng() % 50 != 0;
        if (first) system.on_packet(p, now);
        if (!late.empty()) system.on_packet(late, now), late.clear();
        if (second && rng() % 4 == 0) late = p;
        else if (second) system.on_packet(p, now);
        system.on_timer(now);
        replies();
    }
    // Nothing reaches either line, although the market carries on and can still fill your orders.
    void outage(int packets) {
        late.clear();
        for (int n = 0; n < packets; ++n) {
            now += 20'000;
            exchange.next_packet(now);
            system.on_timer(now);
            replies();
        }
    }
    int resting(Instrument i) const {
        int n = 0;
        for (const auto& [id, o] : exchange.resting()) n += o.instrument == i;
        return n;
    }
    // Lets every gap run out, then compares the books.
    void finish() {
        if (!late.empty()) system.on_packet(late, now);
        for (int n = 0; n < 3; ++n) system.on_timer(now += 1'000'000);
        for (Instrument i = 0; i < 3; ++i)
            if (system.books().valid(i)) CHECK_MSG(system.books().bbo(i) == exchange.bbo(i), "a valid book has the wrong best prices");
    }
};

}  // namespace

TEST("a lossy random market: positions and cash match the exchange") {
    for (unsigned seed = 1; seed <= 3; ++seed) {
        Session s(seed);
        for (int n = 0; n < 4000; ++n) s.step();
        CHECK_MSG(s.fills > 20, "hardly anything was traded");
        s.finish();
    }
}

TEST("one long session against the exchange") {
    Session s(11);
    for (int n = 0; n < 10'000; ++n) s.step();
    CHECK_MSG(s.fills > 50, "hardly anything was traded");
    s.finish();
}

TEST("a long outage: quotes are withdrawn, then trading starts again") {
    for (unsigned seed = 1; seed <= 4; ++seed) {
        Session s(seed);
        for (int n = 0; n < 1000; ++n) s.step();
        s.outage(300 + 100 * static_cast<int>(seed));
        const std::uint64_t fills = s.fills;
        s.system.on_packet(s.exchange.next_packet(s.now), s.now);  // no time passes, so no timer can help
        s.replies();
        int invalid = 0;
        for (Instrument i = 0; i < 3; ++i) invalid += !s.system.books().valid(i);
        CHECK_MSG(invalid >= 2, "the books are still trusted after an outage");
        for (int n = 0; n < 1500; ++n) {
            for (Instrument i = 0; i < 3; ++i)
                if (!s.system.books().valid(i)) CHECK_MSG(s.resting(i) == 0, "an order is in the market for a book that can't be trusted");
            s.step();
        }
        CHECK_MSG(s.fills > fills, "trading didn't start again after the outage");
        s.finish();
    }
}
