#include "solution.hpp"
#include "harness.hpp"
#include <deque>
#include <limits>
#include <map>
#include <random>
#include <set>

namespace {

// Records what was sent. Tests write the replies.
struct Wire {
    std::vector<NewOrder> orders;
    std::vector<std::uint64_t> cancels;
    void send(const NewOrder& o) { orders.push_back(o); }
    void send(const CancelOrder& c) { cancels.push_back(c.id); }
};
using Manager = OrderManager<Wire>;
constexpr std::uint64_t kSecond = 1'000'000'000;

void check_order(const Wire& w, std::size_t count, Instrument i, Side side, Price price, Qty qty) {
    CHECK_EQ(w.orders.size(), count);
    const NewOrder& o = w.orders.back();
    CHECK_EQ(o.instrument, i);
    CHECK_EQ(o.side, side);
    CHECK_EQ(o.price, price);
    CHECK_EQ(o.qty, qty);
    CHECK_MSG(o.id != 0, "an order was sent with an id of 0");
}

// Whether one new order goes out for a target, from a fresh manager.
bool sends(Limits limits, Side side, Quote target) {
    Wire w;
    Manager m(w, 1, limits);
    m.set_target(0, side, target, 0);
    CHECK_EQ(m.blocked(), w.orders.empty() ? 1 : 0);
    return !w.orders.empty();
}

}  // namespace

SAMPLE("the example: a fill crosses with a cancel") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    check_order(w, 1, 0, Side::buy, 100, 10);
    const std::uint64_t id = w.orders[0].id;
    m.set_target(0, Side::buy, {101, 10}, 1);
    CHECK_EQ(w.cancels, (std::vector<std::uint64_t>{id}));
    m.set_target(0, Side::buy, {102, 10}, 2);
    CHECK_EQ(w.cancels.size(), 1);
    CHECK_EQ(w.orders.size(), 1);
    const auto fill = m.on(Filled{id, 100, 4}, 3);
    CHECK(fill.has_value());
    CHECK_EQ(fill->qty, 4);
    CHECK_EQ(m.position(0), 4);
    CHECK_EQ(w.orders.size(), 1);
    m.on(Cancelled{id}, 4);
    check_order(w, 2, 0, Side::buy, 102, 10);
    CHECK_MSG(w.orders[1].id != id, "the id of an old order was used again");
}

SAMPLE("the position limit counts the whole order") {
    Wire w;
    Manager m(w, 1, Limits{.max_position = 15});
    m.set_target(0, Side::buy, {100, 10}, 0);
    CHECK(m.on(Filled{w.orders.at(0).id, 100, 10}, 1).has_value());
    m.set_target(0, Side::buy, {100, 6}, 2);
    CHECK_EQ(w.orders.size(), 1);
    CHECK_EQ(m.blocked(), 1);
    m.set_target(0, Side::buy, {100, 5}, 3);
    check_order(w, 2, 0, Side::buy, 100, 5);
}

TEST("an order that still suits the target is kept") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::sell, {100, 10}, 0);
    const auto id = w.orders.at(0).id;
    m.set_target(0, Side::sell, {100, 10}, 1);
    m.set_target(0, Side::sell, {100, 15}, 2);
    CHECK(m.on(Filled{id, 100, 3}, 3).has_value());
    m.set_target(0, Side::sell, {100, 10}, 4);
    m.set_target(0, Side::sell, {100, 7}, 5);
    CHECK_EQ(w.orders.size(), 1);
    CHECK_EQ(w.cancels.size(), 0);
    m.set_target(0, Side::sell, {100, 6}, 6);  // less than is open
    CHECK_EQ(w.cancels, (std::vector<std::uint64_t>{id}));
}

TEST("a target of nothing cancels, and nothing is sent afterwards") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {}, 0);
    CHECK_EQ(w.orders.size() + w.cancels.size(), 0);
    m.set_target(0, Side::buy, {100, 10}, 1);
    m.set_target(0, Side::buy, {}, 2);
    CHECK_EQ(w.cancels.size(), 1);
    m.on(Cancelled{w.orders.at(0).id}, 3);
    CHECK_EQ(w.orders.size(), 1);
    CHECK_EQ(m.blocked(), 0);
}

TEST("going back to the old target still waits for the cancel") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    m.set_target(0, Side::buy, {101, 10}, 1);
    m.set_target(0, Side::buy, {100, 10}, 2);
    CHECK_EQ(w.orders.size(), 1);
    m.on(Cancelled{w.orders.at(0).id}, 3);
    check_order(w, 2, 0, Side::buy, 100, 10);
    CHECK_EQ(w.cancels.size(), 1);
}

TEST("a complete fill clears the target, even one set after the cancel") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    const auto id = w.orders.at(0).id;
    m.set_target(0, Side::buy, {99, 10}, 1);
    CHECK(m.on(Filled{id, 100, 6}, 2).has_value());
    CHECK(m.on(Filled{id, 100, 4}, 3).has_value());
    CHECK_EQ(m.position(0), 10);
    CHECK_EQ(w.orders.size(), 1);
    m.on(Cancelled{id}, 4);  // no longer live, so it's ignored
    CHECK_EQ(w.orders.size(), 1);
    m.set_target(0, Side::buy, {99, 10}, 5);
    check_order(w, 2, 0, Side::buy, 99, 10);
}

TEST("a rejected order isn't sent again until there's a new target") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    const auto id = w.orders.at(0).id;
    m.on(Rejected{id}, 1);
    m.on(Rejected{id}, 2);
    m.on(Cancelled{id}, 3);
    CHECK_EQ(w.orders.size(), 1);
    m.set_target(0, Side::buy, {100, 10}, 4);
    check_order(w, 2, 0, Side::buy, 100, 10);
    m.on(Rejected{id}, 5);  // the old order again: the new one is still live
    m.set_target(0, Side::buy, {100, 10}, 6);
    CHECK_EQ(w.orders.size(), 2);
    CHECK_EQ(w.cancels.size(), 0);
}

TEST("a cancel you didn't ask for sends the target again") {
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    CHECK(m.on(Filled{w.orders.at(0).id, 100, 4}, 1).has_value());
    m.on(Cancelled{w.orders.at(0).id}, 2);
    check_order(w, 2, 0, Side::buy, 100, 10);
}

TEST("sides and instruments are separate, and fills say which was which") {
    Wire w;
    Manager m(w, 3, Limits{});
    for (Instrument i = 0; i < 3; ++i) {
        m.set_target(i, Side::buy, {100 + i, 5}, 0);
        m.set_target(i, Side::sell, {200 + i, 7}, 0);
    }
    CHECK_EQ(w.orders.size(), 6);
    const std::vector<NewOrder> sent = w.orders;
    std::set<std::uint64_t> ids;
    for (const NewOrder& o : sent) {
        CHECK_MSG(ids.insert(o.id).second, "two orders have the same id");
        const auto f = m.on(Filled{o.id, o.price - 1, 3}, 1);  // the price in the message is the one that counts
        CHECK(f.has_value());
        CHECK_EQ(f->instrument, o.instrument);
        CHECK_EQ(f->side, o.side);
        CHECK_EQ(f->price, o.price - 1);
        CHECK_EQ(f->qty, 3);
        CHECK_EQ(m.position(o.instrument), o.side == Side::buy ? 3 : 0);
    }
    m.set_target(1, Side::sell, {}, 2);
    CHECK_EQ(w.cancels.size(), 1);
}

TEST("a fill that makes no sense halts everything") {
    for (int what = 0; what < 5; ++what) {
        Wire w;
        Manager m(w, 2, Limits{});
        m.set_target(0, Side::buy, {100, 10}, 0);
        m.set_target(1, Side::sell, {100, 10}, 0);
        const auto id = w.orders.at(0).id;
        CHECK(m.on(Filled{id, 100, 4}, 1).has_value());
        const Filled bad[] = {{id, 100, 7}, {id, 100, 0}, {id, 100, -1}, {0, 100, 1}, {id + 1'000'003, 100, 1}};
        CHECK(!m.on(bad[what], 2).has_value());
        CHECK(m.halted());
        CHECK_EQ(m.position(0), 4);
        CHECK_EQ(m.position(1), 0);
        CHECK_EQ(w.cancels.size(), 2);
    }
    Wire w;
    Manager m(w, 1, Limits{});
    m.set_target(0, Side::buy, {100, 10}, 0);
    CHECK(m.on(Filled{w.orders.at(0).id, 100, 10}, 1).has_value());
    CHECK(!m.on(Filled{w.orders.at(0).id, 100, 10}, 2).has_value());  // the same fill twice
    CHECK(m.halted());
    CHECK_EQ(m.position(0), 10);
}

TEST("after a halt, orders are cancelled once, none are sent, and fills still count") {
    Wire w;
    Manager m(w, 2, Limits{});
    CHECK(!m.halted());
    m.set_target(0, Side::buy, {100, 10}, 0);
    m.set_target(0, Side::sell, {110, 10}, 0);
    m.set_target(0, Side::sell, {111, 10}, 0);
    CHECK_EQ(w.cancels.size(), 1);
    m.halt();
    m.halt();
    CHECK(m.halted());
    CHECK_EQ(w.cancels.size(), 2);
    const auto f = m.on(Filled{w.orders.at(0).id, 100, 4}, 1);
    CHECK(f.has_value());
    CHECK_EQ(m.position(0), 4);
    CHECK_EQ(m.blocked(), 0);
    m.on(Cancelled{w.orders[1].id}, 2);  // its target would have been sent
    CHECK_EQ(m.blocked(), 1);
    m.set_target(1, Side::buy, {100, 1}, 3);
    CHECK_EQ(m.blocked(), 2);
    m.set_target(1, Side::buy, {}, 4);
    CHECK_EQ(m.blocked(), 2);
    CHECK_EQ(w.orders.size(), 2);
    CHECK_EQ(w.cancels.size(), 2);
}

TEST("order size and notional limits, with negative and huge prices") {
    const Limits l{.max_order = 20, .max_notional = 1000, .max_position = 1000};
    for (Side s : {Side::buy, Side::sell}) {
        CHECK(sends(l, s, {1, 20}));
        CHECK(!sends(l, s, {1, 21}));
        CHECK(sends(l, s, {100, 10}));
        CHECK(!sends(l, s, {101, 10}));
        CHECK(sends(l, s, {-100, 10}));
        CHECK(!sends(l, s, {-101, 10}));
        CHECK(sends(l, s, {333, 3}));
        CHECK(!sends(l, s, {334, 3}));
        CHECK(sends(l, s, {0, 20}));
        CHECK(!sends(l, s, {std::numeric_limits<Price>::max(), 2}));
        CHECK(!sends(l, s, {std::numeric_limits<Price>::min(), 1}));
        CHECK(!sends(l, s, {std::numeric_limits<Price>::min() / 2, 4}));
    }
}

TEST("the position limit, long and short") {
    Wire w;
    Manager m(w, 2, Limits{.max_order = 100, .max_position = 50});
    m.set_target(0, Side::sell, {100, 51}, 0);
    CHECK_EQ(m.blocked(), 1);
    m.set_target(0, Side::sell, {100, 50}, 0);
    CHECK(m.on(Filled{w.orders.at(0).id, 100, 50}, 0).has_value());
    CHECK_EQ(m.position(0), -50);
    m.set_target(0, Side::sell, {100, 1}, 0);
    CHECK_EQ(m.blocked(), 2);
    m.set_target(0, Side::buy, {99, 100}, 0);  // from 50 short to 50 long
    check_order(w, 2, 0, Side::buy, 99, 100);
    m.set_target(1, Side::sell, {100, 50}, 0);  // each instrument has its own limit
    CHECK_EQ(w.orders.size(), 3);
}

TEST("a blocked target is only tried again by set_target") {
    Wire w;
    Manager m(w, 1, Limits{.max_position = 10});
    m.set_target(0, Side::buy, {100, 5}, 0);
    m.set_target(0, Side::buy, {100, 4}, 1);
    CHECK(m.on(Filled{w.orders.at(0).id, 100, 3}, 2).has_value());
    m.set_target(0, Side::buy, {100, 8}, 3);
    m.on(Cancelled{w.orders[0].id}, 4);  // 3 held, and 8 more is too many
    CHECK_EQ(m.blocked(), 1);
    m.set_target(0, Side::sell, {110, 5}, 5);
    CHECK(m.on(Filled{w.orders.at(1).id, 110, 5}, 6).has_value());
    CHECK_EQ(w.orders.size(), 2);
    m.set_target(0, Side::buy, {100, 8}, 7);
    check_order(w, 3, 0, Side::buy, 100, 8);
    CHECK_EQ(m.blocked(), 1);
}

TEST("the rate limit holds in every one-second window") {
    Wire w;
    Manager m(w, 1, Limits{.max_per_second = 3});
    const auto attempt = [&](std::uint64_t now) {
        const std::size_t before = w.orders.size();
        m.set_target(0, Side::buy, {100, 1}, now);
        const bool sent = w.orders.size() > before;
        if (sent) m.on(Rejected{w.orders.back().id}, now);
        return sent;
    };
    CHECK(attempt(0));
    CHECK(attempt(900'000'000));
    CHECK(attempt(900'000'000));
    CHECK(!attempt(kSecond - 1));
    CHECK(attempt(kSecond));  // the first is now exactly one second old
    CHECK(!attempt(kSecond));
    CHECK(!attempt(kSecond + 899'999'999));
    CHECK(attempt(kSecond + 900'000'000));
    CHECK(attempt(kSecond + 900'000'000));
    CHECK(!attempt(kSecond + 900'000'000));
    CHECK_EQ(m.blocked(), 4);
}

TEST("the rate limit is shared by all instruments, doesn't stop cancels, and can be 0") {
    Wire w;
    Manager m(w, 2, Limits{.max_per_second = 1});
    m.set_target(0, Side::buy, {100, 1}, 5);
    m.set_target(1, Side::buy, {100, 1}, 6);
    CHECK_EQ(w.orders.size(), 1);
    CHECK_EQ(m.blocked(), 1);
    m.set_target(0, Side::buy, {}, 7);
    CHECK_EQ(w.cancels.size(), 1);
    Wire none;
    Manager z(none, 1, Limits{.max_per_second = 0});
    z.set_target(0, Side::buy, {100, 1}, 5 * kSecond);
    CHECK_EQ(none.orders.size(), 0);
    CHECK_EQ(z.blocked(), 1);
}

namespace {

// An exchange that replies late, and checks every message against the rules in the description.
struct Checker {
    struct Slot { std::uint64_t id = 0; Price price = 0; Qty open = 0; bool cancelled = false; Quote target; };
    struct Real { Qty open; Price price; };

    Limits limits;
    std::vector<Slot> slots;  // what the manager knows
    std::vector<std::int64_t> position;
    std::map<std::uint64_t, std::size_t> live;  // id to slot, as the manager knows it
    std::set<std::uint64_t> used;
    std::deque<std::uint64_t> times;
    std::uint64_t now = 0;
    std::deque<std::variant<NewOrder, CancelOrder>> inbox;  // on the way to the exchange
    std::map<std::uint64_t, Real> book;                     // what the exchange has
    std::deque<OrderEvent> outbox;                          // on the way back

    Checker(std::size_t n, Limits l) : limits(l), slots(2 * n), position(n) {}

    void send(const NewOrder& o) {
        const std::size_t at = o.instrument * std::size_t{2} + (o.side == Side::sell);
        Slot& s = slots.at(at);
        CHECK_MSG(s.id == 0, "a new order was sent while the slot's old one was live");
        CHECK_MSG(o.id != 0 && used.insert(o.id).second, "an id was 0, or was used twice");
        CHECK_EQ(o.price, s.target.price);
        CHECK_EQ(o.qty, s.target.qty);
        CHECK_MSG(allowed(at), "an order was sent that breaks a limit");
        times.push_back(now);
        s.id = o.id, s.price = o.price, s.open = o.qty, s.cancelled = false;
        live[o.id] = at;
        inbox.push_back(o);
    }
    void send(const CancelOrder& c) {
        CHECK_MSG(live.count(c.id) == 1, "a cancel was sent for an order that isn't live");
        Slot& s = slots[live[c.id]];
        CHECK_MSG(!s.cancelled, "an order was cancelled twice");
        CHECK_MSG(!suits(s), "an order was cancelled although it suits the target");
        s.cancelled = true;
        inbox.push_back(c);
    }
    static bool suits(const Slot& s) { return s.target.qty >= s.open && s.target.price == s.price; }
    bool allowed(std::size_t at) const {
        const Quote& q = slots[at].target;
        const auto recent = std::count_if(times.begin(), times.end(), [&](std::uint64_t t) { return now - t < kSecond; });
        const std::int64_t after = at % 2 == 0 ? position[at / 2] + q.qty : q.qty - position[at / 2];
        return q.qty <= limits.max_order && std::abs(q.price) * q.qty <= limits.max_notional && after <= limits.max_position &&
               static_cast<std::size_t>(recent) < limits.max_per_second;
    }
    // After the manager has had its say, nothing it should have done may be missing.
    void nothing_missing(std::size_t at) const {
        const Slot& s = slots[at];
        if (s.id != 0) CHECK_MSG(s.cancelled || suits(s), "an order that doesn't suit the target wasn't cancelled");
        else CHECK_MSG(s.target.qty == 0 || !allowed(at), "a target was allowed, but no order was sent");
    }
};

}  // namespace

TEST("random targets, late replies, fills and rejections follow every rule") {
    for (unsigned seed = 1; seed <= 8; ++seed) {
        std::mt19937 rng(seed);
        const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
        Checker x(3, Limits{.max_order = 12, .max_notional = 120, .max_position = 25, .max_per_second = 20});
        OrderManager<Checker> m(x, 3, x.limits);
        for (int step = 0; step < 4000; ++step) {
            x.now += static_cast<std::uint64_t>(pick(40'000'000));
            const int what = pick(10);
            if (what < 4) {
                const auto at = static_cast<std::size_t>(pick(6));
                const Quote q{pick(4) == 0 ? -12 : 8 + pick(3), pick(14)};
                x.slots[at].target = q;
                m.set_target(static_cast<Instrument>(at / 2), at % 2 ? Side::sell : Side::buy, q, x.now);
                x.nothing_missing(at);
            } else if (what < 6 && !x.inbox.empty()) {
                const auto msg = x.inbox.front();
                x.inbox.pop_front();
                if (const auto* o = std::get_if<NewOrder>(&msg)) {
                    if (pick(8) == 0) x.outbox.push_back(Rejected{o->id});
                    else x.book[o->id] = {o->qty, o->price};
                } else if (const auto id = std::get<CancelOrder>(msg).id; x.book.erase(id)) {
                    x.outbox.push_back(Cancelled{id});
                }
            } else if (what < 8 && !x.book.empty()) {
                const auto it = std::next(x.book.begin(), pick(static_cast<int>(x.book.size())));
                const Qty n = 1 + pick(it->second.open);
                x.outbox.push_back(Filled{it->first, it->second.price, n});
                if ((it->second.open -= n) == 0) x.book.erase(it);
            } else if (!x.outbox.empty()) {
                const OrderEvent e = x.outbox.front();
                x.outbox.pop_front();
                const std::uint64_t id = std::visit([](const auto& v) { return v.id; }, e);
                const std::size_t at = x.live.at(id);
                Checker::Slot& s = x.slots[at];
                if (const auto* f = std::get_if<Filled>(&e)) {
                    x.position[at / 2] += at % 2 ? -f->qty : f->qty;
                    if ((s.open -= f->qty) == 0) s = {}, x.live.erase(id);
                    CHECK(m.on(*f, x.now).has_value());
                } else if (const auto* r = std::get_if<Rejected>(&e)) {
                    s = {}, x.live.erase(id);
                    m.on(*r, x.now);
                } else {
                    s.id = 0, s.open = 0, x.live.erase(id);
                    m.on(std::get<Cancelled>(e), x.now);
                    x.nothing_missing(at);
                }
            }
            for (Instrument i = 0; i < 3; ++i) CHECK_EQ(m.position(i), x.position[i]);
            CHECK(!m.halted());
        }
        CHECK(x.used.size() > 200);
    }
}
