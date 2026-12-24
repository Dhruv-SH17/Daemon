#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>

using Events = std::vector<Event>;

// Prints every field, so a field that should be 0 and isn't shows up as a difference.
std::string text(const Event& e) {
    const char* name = "INVALID";
    switch (e.type) {
        case EventType::accepted: name = "accepted"; break;
        case EventType::rejected: name = "rejected"; break;
        case EventType::trade: name = "trade"; break;
        case EventType::rested: name = "rested"; break;
        case EventType::cancelled: name = "cancelled"; break;
    }
    std::string s = std::string(name) + " id=" + std::to_string(e.id);
    if (e.resting_id) s += " resting_id=" + std::to_string(e.resting_id);
    if (e.price) s += " price=" + std::to_string(e.price);
    if (e.qty) s += " qty=" + std::to_string(e.qty);
    return s;
}
std::string text(const Events& events) {
    std::string s;
    for (const Event& e : events) s += (s.empty() ? "" : "; ") + text(e);
    return s;
}

std::string accepted(std::uint64_t id, std::uint32_t qty) { return text(Event{EventType::accepted, id, 0, 0, qty}); }
std::string rejected(std::uint64_t id) { return text(Event{EventType::rejected, id, 0, 0, 0}); }
std::string trade(std::uint64_t id, std::uint64_t resting, std::int64_t price, std::uint32_t qty) {
    return "; " + text(Event{EventType::trade, id, resting, price, qty});
}
std::string rested(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
    return "; " + text(Event{EventType::rested, id, 0, price, qty});
}
std::string cancelled(std::uint64_t id, std::uint32_t qty) { return text(Event{EventType::cancelled, id, 0, 0, qty}); }

template <class Engine>
struct Rig {
    Engine engine;
    std::string submit(const NewOrder& o) {
        Events out;
        engine.submit(o, out);
        return text(out);
    }
    std::string cancel(std::uint64_t id) {
        Events out;
        engine.cancel(id, out);
        return text(out);
    }
    std::string buy(std::uint64_t id, std::int64_t price, std::uint32_t qty, OrderType t = OrderType::limit) {
        return submit({id, Side::buy, t, price, qty});
    }
    std::string sell(std::uint64_t id, std::int64_t price, std::uint32_t qty, OrderType t = OrderType::limit) {
        return submit({id, Side::sell, t, price, qty});
    }
    std::string top() {
        const auto b = engine.best(Side::buy), a = engine.best(Side::sell);
        return (b ? std::to_string(*b) : "none") + " / " + (a ? std::to_string(*a) : "none");
    }
};
using R = Rig<MatchingEngine>;

SAMPLE("limit orders: best price first, at the resting price") {
    R r;
    CHECK_EQ(r.sell(1, 101, 10), accepted(1, 10) + rested(1, 101, 10));
    CHECK_EQ(r.sell(2, 100, 5), accepted(2, 5) + rested(2, 100, 5));
    CHECK_EQ(r.buy(3, 101, 12), accepted(3, 12) + trade(3, 2, 100, 5) + trade(3, 1, 101, 7));
    CHECK_EQ(r.top(), "none / 101");
    CHECK_EQ(r.engine.qty_at(Side::sell, 101), 3);
}

SAMPLE("fill or kill needs the full quantity, IOC takes what it can") {
    R r;
    r.sell(1, 101, 3);
    CHECK_EQ(r.buy(4, 101, 4, OrderType::fok), accepted(4, 4) + "; " + cancelled(4, 4));
    CHECK_EQ(r.engine.qty_at(Side::sell, 101), 3);
    CHECK_EQ(r.buy(5, 101, 4, OrderType::ioc), accepted(5, 4) + trade(5, 1, 101, 3) + "; " + cancelled(5, 1));
    CHECK_EQ(r.top(), "none / none");
}

SAMPLE("cancelling an order") {
    R r;
    r.buy(1, 100, 10);
    CHECK_EQ(r.cancel(1), cancelled(1, 10));
    CHECK_EQ(r.cancel(1), rejected(1));
    CHECK_EQ(r.top(), "none / none");
}

TEST("time priority at one price, and a partial fill keeps its place") {
    R r;
    r.buy(1, 50, 10);
    r.buy(2, 50, 10);
    r.buy(3, 50, 10);
    CHECK_EQ(r.sell(4, 50, 4), accepted(4, 4) + trade(4, 1, 50, 4));
    CHECK_EQ(r.engine.qty_at(Side::buy, 50), 26);
    CHECK_EQ(r.sell(5, 50, 8), accepted(5, 8) + trade(5, 1, 50, 6) + trade(5, 2, 50, 2));
    CHECK_EQ(r.sell(6, 50, 18), accepted(6, 18) + trade(6, 2, 50, 8) + trade(6, 3, 50, 10));
    CHECK_EQ(r.top(), "none / none");
}

TEST("an incoming sell gets the highest buy first, at its price") {
    R r;
    r.buy(1, 98, 5);
    r.buy(2, 100, 5);
    r.buy(3, 99, 5);
    CHECK_EQ(r.sell(4, 99, 20), accepted(4, 20) + trade(4, 2, 100, 5) + trade(4, 3, 99, 5) + rested(4, 99, 10));
    CHECK_EQ(r.top(), "98 / 99");
    CHECK_EQ(r.engine.qty_at(Side::sell, 99), 10);
}

TEST("a limit order that doesn't cross trades nothing") {
    R r;
    r.sell(1, 101, 5);
    CHECK_EQ(r.buy(2, 100, 5), accepted(2, 5) + rested(2, 100, 5));
    CHECK_EQ(r.top(), "100 / 101");
    CHECK_EQ(r.buy(3, 100, 5, OrderType::ioc), accepted(3, 5) + "; " + cancelled(3, 5));
    CHECK_EQ(r.sell(4, 101, 5, OrderType::fok), accepted(4, 5) + "; " + cancelled(4, 5));
    CHECK_EQ(r.top(), "100 / 101");
}

TEST("market orders ignore their price, and never rest") {
    R r;
    CHECK_EQ(r.buy(1, 100, 5, OrderType::market), accepted(1, 5) + "; " + cancelled(1, 5));
    r.sell(2, 100, 5);
    r.sell(3, 1'000'000, 5);
    CHECK_EQ(r.buy(4, -7, 7, OrderType::market), accepted(4, 7) + trade(4, 2, 100, 5) + trade(4, 3, 1'000'000, 2));
    CHECK_EQ(r.buy(5, 0, 7, OrderType::market), accepted(5, 7) + trade(5, 3, 1'000'000, 3) + "; " + cancelled(5, 4));
    CHECK_EQ(r.top(), "none / none");
    r.buy(6, -50, 5);
    CHECK_EQ(r.sell(7, 999, 5, OrderType::market), accepted(7, 5) + trade(7, 6, -50, 5));
}

TEST("fill or kill counts only acceptable prices") {
    R r;
    r.sell(1, 100, 5);
    r.sell(2, 101, 5);
    r.sell(3, 102, 5);
    CHECK_EQ(r.buy(4, 101, 11, OrderType::fok), accepted(4, 11) + "; " + cancelled(4, 11));
    CHECK_EQ(r.engine.qty_at(Side::sell, 100), 5);
    CHECK_EQ(r.buy(5, 101, 10, OrderType::fok), accepted(5, 10) + trade(5, 1, 100, 5) + trade(5, 2, 101, 5));
    CHECK_EQ(r.buy(6, 102, 3, OrderType::fok), accepted(6, 3) + trade(6, 3, 102, 3));
    CHECK_EQ(r.engine.qty_at(Side::sell, 102), 2);
}

TEST("quantities at a price can pass 32 bits") {
    constexpr std::uint32_t big = 4'000'000'000u;
    R r;
    r.buy(1, 10, big);
    r.buy(2, 10, big);
    CHECK_EQ(r.engine.qty_at(Side::buy, 10), 8'000'000'000ull);
    CHECK_EQ(r.sell(3, 10, big + 1, OrderType::fok), accepted(3, big + 1) + trade(3, 1, 10, big) + trade(3, 2, 10, 1));
    CHECK_EQ(r.engine.qty_at(Side::buy, 10), big - 1);
}

TEST("rejected orders") {
    R r;
    r.buy(1, 100, 5);
    CHECK_EQ(r.buy(2, 100, 0), rejected(2));
    CHECK_EQ(r.buy(2, 100, 0, OrderType::market), rejected(2));
    CHECK_EQ(r.sell(1, 100, 5), rejected(1));
    CHECK_EQ(r.sell(1, 100, 5, OrderType::market), rejected(1));
    CHECK_EQ(r.engine.qty_at(Side::buy, 100), 5);
    CHECK_EQ(r.cancel(2), rejected(2));
}

TEST("an id can be reused once its order has left the book") {
    R r;
    r.buy(1, 100, 5);
    r.sell(2, 100, 5);  // fills order 1, and never rests itself
    CHECK_EQ(r.cancel(1), rejected(1));
    CHECK_EQ(r.cancel(2), rejected(2));
    CHECK_EQ(r.sell(1, 90, 3), accepted(1, 3) + rested(1, 90, 3));
    CHECK_EQ(r.cancel(1), cancelled(1, 3));
    CHECK_EQ(r.buy(1, 80, 4), accepted(1, 4) + rested(1, 80, 4));
    CHECK_EQ(r.buy(2, 80, 4, OrderType::ioc), accepted(2, 4) + "; " + cancelled(2, 4));
    CHECK_EQ(r.buy(2, 80, 4), accepted(2, 4) + rested(2, 80, 4));
}

TEST("cancel reports what's left, and closes the gap in the queue") {
    R r;
    for (std::uint64_t id = 1; id <= 4; ++id) r.sell(id, 10, 10);
    r.buy(5, 10, 3);
    CHECK_EQ(r.cancel(1), cancelled(1, 7));
    CHECK_EQ(r.cancel(3), cancelled(3, 10));
    CHECK_EQ(r.engine.qty_at(Side::sell, 10), 20);
    CHECK_EQ(r.buy(6, 10, 30), accepted(6, 30) + trade(6, 2, 10, 10) + trade(6, 4, 10, 10) + rested(6, 10, 10));
    CHECK_EQ(r.cancel(6), cancelled(6, 10));
    CHECK_EQ(r.engine.qty_at(Side::buy, 10), 0);
}

TEST("the remainder of a limit order joins the back of its level") {
    R r;
    r.sell(1, 100, 5);
    r.buy(2, 100, 8);  // trades 5, rests 3
    r.buy(3, 100, 5);
    CHECK_EQ(r.sell(4, 100, 4), accepted(4, 4) + trade(4, 2, 100, 3) + trade(4, 3, 100, 1));
}

TEST("events are appended to the output") {
    MatchingEngine engine;
    Events out{{EventType::trade, 9, 8, 7, 6}};
    engine.submit({1, Side::buy, OrderType::limit, 100, 5}, out);
    engine.cancel(1, out);
    CHECK_EQ(text(out), text(Event{EventType::trade, 9, 8, 7, 6}) + "; " + accepted(1, 5) + rested(1, 100, 5) + "; " + cancelled(1, 5));
}

TEST("extreme and negative prices") {
    constexpr auto lo = std::numeric_limits<std::int64_t>::min(), hi = std::numeric_limits<std::int64_t>::max();
    R r;
    r.buy(1, lo, 1);
    r.buy(2, -5, 1);
    r.sell(3, hi, 1);
    CHECK_EQ(r.top(), "-5 / " + std::to_string(hi));
    CHECK_EQ(r.sell(4, lo, 3), accepted(4, 3) + trade(4, 2, -5, 1) + trade(4, 1, lo, 1) + rested(4, lo, 1));
    CHECK_EQ(r.buy(5, hi, 3), accepted(5, 3) + trade(5, 4, lo, 1) + trade(5, 3, hi, 1) + rested(5, hi, 1));
    CHECK_EQ(r.top(), std::to_string(hi) + " / none");
}

// The rules written as plainly as possible: one list of orders in arrival order, searched every time.
class SimpleEngine {
    struct Resting { std::uint64_t id; Side side; std::int64_t price; std::uint32_t qty; };
    std::vector<Resting> book_;

    static bool acceptable(const NewOrder& o, const Resting& r) {
        if (r.side == o.side) return false;
        if (o.type == OrderType::market) return true;
        return o.side == Side::buy ? r.price <= o.price : r.price >= o.price;
    }
    auto find(std::uint64_t id) {
        return std::find_if(book_.begin(), book_.end(), [&](const Resting& r) { return r.id == id; });
    }

public:
    void submit(const NewOrder& o, Events& out) {
        if (o.qty == 0 || find(o.id) != book_.end()) {
            out.push_back({EventType::rejected, o.id});
            return;
        }
        out.push_back({EventType::accepted, o.id, 0, 0, o.qty});
        std::uint32_t left = o.qty;
        std::uint64_t available = 0;
        for (const Resting& r : book_) if (acceptable(o, r)) available += r.qty;
        while (left > 0 && (o.type != OrderType::fok || available >= o.qty)) {
            auto best = book_.end();
            for (auto it = book_.begin(); it != book_.end(); ++it) {
                if (!acceptable(o, *it)) continue;
                if (best == book_.end() || (o.side == Side::buy ? it->price < best->price : it->price > best->price)) best = it;
            }
            if (best == book_.end()) break;
            const std::uint32_t n = std::min(left, best->qty);
            out.push_back({EventType::trade, o.id, best->id, best->price, n});
            left -= n;
            best->qty -= n;
            if (best->qty == 0) book_.erase(best);
        }
        if (left == 0) return;
        if (o.type == OrderType::limit) {
            book_.push_back({o.id, o.side, o.price, left});
            out.push_back({EventType::rested, o.id, 0, o.price, left});
        } else {
            out.push_back({EventType::cancelled, o.id, 0, 0, left});
        }
    }
    void cancel(std::uint64_t id, Events& out) {
        const auto it = find(id);
        if (it == book_.end()) {
            out.push_back({EventType::rejected, id});
            return;
        }
        out.push_back({EventType::cancelled, id, 0, 0, it->qty});
        book_.erase(it);
    }
    std::optional<std::int64_t> best(Side side) const {
        std::optional<std::int64_t> b;
        for (const Resting& r : book_)
            if (r.side == side && (!b || (side == Side::buy ? r.price > *b : r.price < *b))) b = r.price;
        return b;
    }
    std::uint64_t qty_at(Side side, std::int64_t price) const {
        std::uint64_t n = 0;
        for (const Resting& r : book_) if (r.side == side && r.price == price) n += r.qty;
        return n;
    }
};

TEST("randomised: every event matches a simple engine") {
    std::mt19937 rng(77);
    for (int round = 0; round < 40; ++round) {
        Rig<MatchingEngine> r;
        Rig<SimpleEngine> m;
        const std::uint32_t ids = 10 + rng() % 80, prices = 2 + rng() % 12, max_qty = 2 + rng() % 40;
        for (int step = 0; step < 1000; ++step) {
            const std::string at = "round " + std::to_string(round) + " step " + std::to_string(step) + ": ";
            const std::uint64_t id = 1 + rng() % ids;
            if (rng() % 4 == 0) {
                CHECK_EQ(at + r.cancel(id), at + m.cancel(id));
            } else {
                const auto t = rng() % 10;
                const OrderType type = t < 6 ? OrderType::limit : t < 7 ? OrderType::market : t < 8 ? OrderType::ioc : OrderType::fok;
                const Side side = rng() % 2 ? Side::buy : Side::sell;
                const auto price = static_cast<std::int64_t>(rng() % prices) - 3;
                const NewOrder o{id, side, type, price, static_cast<std::uint32_t>(rng() % max_qty)};
                CHECK_EQ(at + r.submit(o), at + m.submit(o));
            }
            CHECK_EQ(at + r.top(), at + m.top());
            for (Side side : {Side::buy, Side::sell}) {
                const auto price = static_cast<std::int64_t>(rng() % prices) - 3;
                CHECK_EQ(r.engine.qty_at(side, price), m.engine.qty_at(side, price));
            }
        }
    }
}

// A deep book, then a mix of new orders, cancels and small aggressive orders.
struct Action { bool is_cancel; NewOrder order; };

template <class Engine>
double time_actions(const std::vector<Action>& build, const std::vector<Action>& run, int reps, std::size_t& events) {
    double best = 1e300;
    for (int i = 0; i < reps; ++i) {
        auto engine = std::make_unique<Engine>();
        Events out;
        out.reserve(8 * (build.size() + run.size()));
        const auto apply = [&](const std::vector<Action>& actions) {
            for (const Action& a : actions) {
                if (a.is_cancel) engine->cancel(a.order.id, out);
                else engine->submit(a.order, out);
            }
        };
        apply(build);
        best = std::min(best, jh::best_ns(1, [&] { apply(run); }));
        events = out.size();
    }
    return best / static_cast<double>(run.size());
}

PERF_TEST("a deep book with frequent cancels") {
    std::mt19937 rng(3);
    std::vector<Action> build, run;
    std::vector<std::uint64_t> ids;
    std::uint64_t next = 1;
    const auto passive = [&] {
        const Side side = rng() % 2 ? Side::buy : Side::sell;
        const auto ticks = static_cast<std::int64_t>(std::min(rng() % 20, rng() % 20));
        ids.push_back(next);
        return Action{false, {next++, side, OrderType::limit, side == Side::buy ? 1000 - ticks : 1001 + ticks, static_cast<std::uint32_t>(1 + rng() % 100)}};
    };
    for (int i = 0; i < 20'000; ++i) build.push_back(passive());
    for (int i = 0; i < 10'000; ++i) {
        const auto r = rng() % 100;
        if (r < 45) {
            run.push_back(passive());
        } else if (r < 90) {
            const std::size_t k = rng() % ids.size();
            run.push_back({true, {ids[k], Side::buy, OrderType::limit, 0, 0}});
            ids[k] = ids.back();
            ids.pop_back();
        } else {
            const Side side = rng() % 2 ? Side::buy : Side::sell;
            run.push_back({false, {next++, side, OrderType::ioc, side == Side::buy ? 1001 : 1000, static_cast<std::uint32_t>(1 + rng() % 200)}});
        }
    }
    std::size_t events = 0, model_events = 0;
    const double ours = time_actions<MatchingEngine>(build, run, 5, events);
    const double simple = time_actions<SimpleEngine>(build, run, 1, model_events);
    CHECK_EQ(events, model_events);
    jh::metric("your engine", ours, "ns/request");
    jh::metric("engine that searches every order", simple, "ns/request");
    CHECK_MSG(ours * 5 < simple, "less than 5x as fast as an engine that searches every resting order");
}

PERF_TEST("cancel doesn't search the orders at its price") {
    constexpr std::size_t n = 50'000, cancels = 5'000;
    std::vector<std::uint64_t> ids(n);
    std::iota(ids.begin(), ids.end(), std::uint64_t{1});
    std::vector<std::uint64_t> victims = ids;
    std::shuffle(victims.begin(), victims.end(), std::mt19937(4));
    victims.resize(cancels);

    double ours = 1e300;
    for (int rep = 0; rep < 5; ++rep) {
        auto engine = std::make_unique<MatchingEngine>();
        Events out;
        out.reserve(2 * n + cancels);
        for (std::uint64_t id : ids) engine->submit({id, Side::sell, OrderType::limit, 100, 1}, out);
        ours = std::min(ours, jh::best_ns(1, [&] {
            for (std::uint64_t id : victims) engine->cancel(id, out);
        }));
        CHECK_EQ(engine->qty_at(Side::sell, 100), n - cancels);
    }
    const double search = jh::best_ns(3, [&] {  // finding each id in a plain array
        for (std::uint64_t id : victims) jh::do_not_optimize(std::find(ids.begin(), ids.end(), id));
    });
    jh::metric("cancel, 50,000 orders at the price", ours / cancels, "ns");
    jh::metric("searching an array of 50,000 ids", search / cancels, "ns");
    CHECK_MSG(ours < search, "slower than searching an array of every order at the price");
}
