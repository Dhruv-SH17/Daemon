#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

std::string text(const Level& l) {
    return std::to_string(l.price) + ": " + std::to_string(l.qty) + " in " + std::to_string(l.orders);
}
std::string text(const std::optional<Level>& l) { return l ? text(*l) : "none"; }
std::string text(const std::optional<std::uint64_t>& id) { return id ? std::to_string(*id) : "none"; }

template <class Book>
std::string depth_text(const Book& book, Side side, std::size_t n = 64) {
    std::vector<Level> out(n);
    const std::size_t got = book.depth(side, out);
    CHECK(got <= n);
    std::string s;
    for (std::size_t i = 0; i < got; ++i) s += (i ? ", " : "") + text(out[i]);
    return s;
}

SAMPLE("the example from the description") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 100, 50));
    CHECK(book.add(2, Side::buy, 100, 30));
    CHECK(book.add(3, Side::buy, 99, 10));
    CHECK_EQ(text(book.best_bid()), "100: 80 in 2");
    CHECK_EQ(text(book.front(Side::buy)), "1");
    CHECK(book.modify(1, 100, 60));
    CHECK_EQ(text(book.front(Side::buy)), "2");
    CHECK(book.reduce(2, 10));
    CHECK_EQ(text(book.best_bid()), "100: 80 in 2");
    CHECK(book.cancel(1));
    CHECK(book.cancel(2));
    CHECK_EQ(text(book.best_bid()), "99: 10 in 1");
}

SAMPLE("depth lists the best levels first on both sides") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 98, 1));
    CHECK(book.add(2, Side::buy, 100, 2));
    CHECK(book.add(3, Side::buy, 99, 3));
    CHECK(book.add(4, Side::sell, 103, 4));
    CHECK(book.add(5, Side::sell, 101, 5));
    CHECK(book.add(6, Side::sell, 101, 6));
    CHECK_EQ(depth_text(book, Side::buy), "100: 2 in 1, 99: 3 in 1, 98: 1 in 1");
    CHECK_EQ(depth_text(book, Side::sell), "101: 11 in 2, 103: 4 in 1");
    CHECK_EQ(depth_text(book, Side::buy, 2), "100: 2 in 1, 99: 3 in 1");
    CHECK_EQ(text(book.best_ask()), "101: 11 in 2");
}

SAMPLE("rejected calls change nothing") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 100, 50));
    CHECK(!book.add(1, Side::sell, 200, 5));
    CHECK(!book.add(2, Side::buy, 100, 0));
    CHECK(!book.cancel(2));
    CHECK(!book.reduce(2, 1));
    CHECK(!book.reduce(1, 0));
    CHECK(!book.modify(2, 100, 1));
    CHECK(!book.modify(1, 100, 0));
    CHECK_EQ(book.size(), 1);
    CHECK_EQ(depth_text(book, Side::buy), "100: 50 in 1");
    CHECK_EQ(depth_text(book, Side::sell), "");
}

TEST("an empty book") {
    OrderBook book;
    CHECK_EQ(text(book.best_bid()), "none");
    CHECK_EQ(text(book.best_ask()), "none");
    CHECK_EQ(text(book.front(Side::buy)), "none");
    CHECK_EQ(text(book.front(Side::sell)), "none");
    CHECK_EQ(book.size(), 0);
    CHECK_EQ(depth_text(book, Side::buy), "");
}

TEST("a rejected add with a new id leaves the id free") {
    OrderBook book;
    CHECK(!book.add(7, Side::buy, 100, 0));
    CHECK_EQ(book.size(), 0);
    CHECK(!book.cancel(7));
    CHECK(book.add(7, Side::buy, 100, 1));
}

TEST("depth leaves unused entries alone, and accepts an empty span") {
    OrderBook book;
    CHECK(book.add(1, Side::sell, 5, 6));
    std::vector<Level> out(3, Level{-1, 77, 88});
    CHECK_EQ(book.depth(Side::sell, out), 1);
    CHECK_EQ(text(out[0]), "5: 6 in 1");
    CHECK_EQ(text(out[1]), "-1: 77 in 88");
    CHECK_EQ(text(out[2]), "-1: 77 in 88");
    CHECK_EQ(book.depth(Side::sell, std::span<Level>{}), 0);
    CHECK_EQ(book.depth(Side::buy, out), 0);
    CHECK_EQ(text(out[0]), "5: 6 in 1");
}

TEST("reduce keeps priority, and removes the order when nothing is left") {
    OrderBook book;
    CHECK(book.add(1, Side::sell, 10, 5));
    CHECK(book.add(2, Side::sell, 10, 5));
    CHECK(book.reduce(1, 4));
    CHECK_EQ(text(book.front(Side::sell)), "1");
    CHECK_EQ(text(book.best_ask()), "10: 6 in 2");
    CHECK(book.reduce(1, 1));
    CHECK_EQ(text(book.front(Side::sell)), "2");
    CHECK_EQ(text(book.best_ask()), "10: 5 in 1");
    CHECK(!book.reduce(1, 1));
    CHECK(book.reduce(2, 4'000'000'000u));  // more than the order has
    CHECK_EQ(text(book.best_ask()), "none");
    CHECK_EQ(book.size(), 0);
}

TEST("modify keeps priority only for the same price and no more quantity") {
    OrderBook book;
    for (std::uint64_t id = 1; id <= 3; ++id) CHECK(book.add(id, Side::buy, 50, 10));
    CHECK(book.modify(1, 50, 10));  // unchanged
    CHECK_EQ(text(book.front(Side::buy)), "1");
    CHECK(book.modify(1, 50, 4));  // smaller
    CHECK_EQ(text(book.front(Side::buy)), "1");
    CHECK_EQ(text(book.best_bid()), "50: 24 in 3");
    CHECK(book.modify(1, 50, 5));  // larger than the 4 it now has
    CHECK_EQ(text(book.front(Side::buy)), "2");
    CHECK_EQ(text(book.best_bid()), "50: 25 in 3");
    CHECK(book.modify(2, 49, 10));  // new price
    CHECK(book.modify(2, 50, 10));  // and back again
    CHECK_EQ(text(book.front(Side::buy)), "3");
    CHECK_EQ(depth_text(book, Side::buy), "50: 25 in 3");
    CHECK(book.cancel(3));
    CHECK_EQ(text(book.front(Side::buy)), "1");
    CHECK(book.cancel(1));
    CHECK_EQ(text(book.front(Side::buy)), "2");
}

TEST("modify can move the only order on a side") {
    OrderBook book;
    CHECK(book.add(1, Side::sell, 10, 5));
    CHECK(book.modify(1, 20, 6));
    CHECK_EQ(depth_text(book, Side::sell), "20: 6 in 1");
    CHECK(book.modify(1, 20, 60));
    CHECK_EQ(depth_text(book, Side::sell), "20: 60 in 1");
    CHECK_EQ(depth_text(book, Side::buy), "");
    CHECK_EQ(book.size(), 1);
}

TEST("cancelling from the front, middle and back of a queue") {
    OrderBook book;
    for (std::uint64_t id = 1; id <= 5; ++id) CHECK(book.add(id, Side::buy, 7, 1));
    CHECK(book.cancel(3));
    CHECK(book.cancel(5));
    CHECK(book.cancel(1));
    CHECK(book.add(6, Side::buy, 7, 1));
    for (const char* want : {"2", "4", "6"}) {
        CHECK_EQ(text(book.front(Side::buy)), want);
        CHECK(book.cancel(*book.front(Side::buy)));
    }
    CHECK_EQ(text(book.best_bid()), "none");
}

TEST("an id can be reused, on the other side too") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 100, 5));
    CHECK(book.cancel(1));
    CHECK(!book.cancel(1));
    CHECK(book.add(1, Side::sell, 90, 6));
    CHECK_EQ(depth_text(book, Side::buy), "");
    CHECK_EQ(depth_text(book, Side::sell), "90: 6 in 1");
}

TEST("extreme and negative prices sort correctly") {
    constexpr auto lo = std::numeric_limits<std::int64_t>::min(), hi = std::numeric_limits<std::int64_t>::max();
    OrderBook book;
    std::uint64_t id = 0;
    for (Side side : {Side::buy, Side::sell})
        for (std::int64_t p : {std::int64_t{0}, lo, std::int64_t{-1}, hi, std::int64_t{1}}) CHECK(book.add(id++, side, p, 1));
    const std::string l = std::to_string(lo), h = std::to_string(hi);
    CHECK_EQ(depth_text(book, Side::buy), h + ": 1 in 1, 1: 1 in 1, 0: 1 in 1, -1: 1 in 1, " + l + ": 1 in 1");
    CHECK_EQ(depth_text(book, Side::sell), l + ": 1 in 1, -1: 1 in 1, 0: 1 in 1, 1: 1 in 1, " + h + ": 1 in 1");
}

TEST("a crossed book is stored as given") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 105, 1));
    CHECK(book.add(2, Side::sell, 100, 2));
    CHECK(book.add(3, Side::sell, 105, 3));
    CHECK_EQ(text(book.best_bid()), "105: 1 in 1");
    CHECK_EQ(depth_text(book, Side::sell), "100: 2 in 1, 105: 3 in 1");
    CHECK_EQ(book.size(), 3);
}

TEST("a level's total can pass 32 bits") {
    OrderBook book;
    for (std::uint64_t id = 0; id < 3; ++id) CHECK(book.add(id, Side::buy, 1, 4'000'000'000u));
    CHECK_EQ(text(book.best_bid()), "1: 12000000000 in 3");
    CHECK(book.cancel(1));
    CHECK_EQ(text(book.best_bid()), "1: 8000000000 in 2");
}

// A simple book: it searches the level's queue for every cancel.
class ScanningBook {
    struct Order { std::uint64_t id; std::uint32_t qty; };
    struct Where { Side side; std::int64_t price; };
    std::map<std::int64_t, std::vector<Order>> side_[2];
    std::unordered_map<std::uint64_t, Where> where_;

    auto& levels(Side s) { return side_[s == Side::sell]; }
    const auto& levels(Side s) const { return side_[s == Side::sell]; }
    static auto find(std::vector<Order>& q, std::uint64_t id) {
        return std::find_if(q.begin(), q.end(), [&](const Order& o) { return o.id == id; });
    }
    static Level total(std::int64_t price, const std::vector<Order>& q) {
        Level l{price, 0, 0};
        for (const Order& o : q) { l.qty += o.qty; ++l.orders; }
        return l;
    }

public:
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty) {
        if (qty == 0 || where_.count(id)) return false;
        levels(side)[price].push_back({id, qty});
        where_[id] = {side, price};
        return true;
    }
    bool cancel(std::uint64_t id) {
        const auto it = where_.find(id);
        if (it == where_.end()) return false;
        auto& side = levels(it->second.side);
        auto& q = side[it->second.price];
        q.erase(find(q, id));
        if (q.empty()) side.erase(it->second.price);
        where_.erase(it);
        return true;
    }
    bool reduce(std::uint64_t id, std::uint32_t by) {
        const auto it = where_.find(id);
        if (it == where_.end() || by == 0) return false;
        auto& q = levels(it->second.side)[it->second.price];
        const auto o = find(q, id);
        if (by >= o->qty) return cancel(id);
        o->qty -= by;
        return true;
    }
    bool modify(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
        const auto it = where_.find(id);
        if (it == where_.end() || qty == 0) return false;
        const Where w = it->second;
        auto& q = levels(w.side)[w.price];
        const auto o = find(q, id);
        if (price == w.price && qty <= o->qty) {
            o->qty = qty;
            return true;
        }
        cancel(id);
        return add(id, w.side, price, qty);
    }
    std::size_t depth(Side side, std::span<Level> out) const {
        std::size_t n = 0;
        const auto& m = levels(side);
        if (side == Side::buy) for (auto it = m.rbegin(); it != m.rend() && n < out.size(); ++it) out[n++] = total(it->first, it->second);
        else for (auto it = m.begin(); it != m.end() && n < out.size(); ++it) out[n++] = total(it->first, it->second);
        return n;
    }
    std::optional<Level> best(Side side) const {
        Level l{};
        if (!depth(side, {&l, 1})) return std::nullopt;
        return l;
    }
    std::optional<std::uint64_t> front(Side side) const {
        const auto& m = levels(side);
        if (m.empty()) return std::nullopt;
        return (side == Side::buy ? m.rbegin()->second : m.begin()->second).front().id;
    }
    std::size_t size() const { return where_.size(); }
};

TEST("randomised: matches a simple book") {
    std::mt19937 rng(31);
    for (int round = 0; round < 20; ++round) {
        OrderBook book;
        ScanningBook model;
        const std::uint32_t ids = 5 + rng() % 60, prices = 1 + rng() % 12;
        for (int step = 0; step < 1500; ++step) {
            const std::uint64_t id = rng() % ids;
            const std::int64_t price = static_cast<std::int64_t>(rng() % prices) - 5;
            const std::uint32_t qty = rng() % 12;
            const Side side = rng() % 2 ? Side::buy : Side::sell;
            const std::string at = "round " + std::to_string(round) + " step " + std::to_string(step) + ": ";
            const auto same = [&](const char* call, bool got, bool want) {
                CHECK_EQ(at + call + (got ? " true" : " false"), at + call + (want ? " true" : " false"));
            };
            switch (rng() % 6) {
                case 0:
                case 1:
                case 2: same("add", book.add(id, side, price, qty), model.add(id, side, price, qty)); break;
                case 3: same("cancel", book.cancel(id), model.cancel(id)); break;
                case 4: same("reduce", book.reduce(id, qty), model.reduce(id, qty)); break;
                default: same("modify", book.modify(id, price, qty), model.modify(id, price, qty));
            }
            CHECK_EQ(at + text(book.best_bid()), at + text(model.best(Side::buy)));
            CHECK_EQ(at + text(book.best_ask()), at + text(model.best(Side::sell)));
            CHECK_EQ(book.size(), model.size());
            for (Side s : {Side::buy, Side::sell}) {
                CHECK_EQ(at + text(book.front(s)), at + text(model.front(s)));
                CHECK_EQ(at + depth_text(book, s), at + depth_text(model, s));
            }
        }
        // Empty the book from the front, which checks the whole queue order.
        for (Side s : {Side::buy, Side::sell})
            while (model.front(s)) {
                CHECK_EQ(text(book.front(s)), text(model.front(s)));
                CHECK(book.cancel(*model.front(s)));
                model.cancel(*model.front(s));
            }
        CHECK_EQ(book.size(), 0);
    }
}

// Adds and cancels, mostly within a few ticks of the best price, in a book with long queues.
struct Op { enum Kind : std::uint8_t { add, cancel, reduce } kind; Side side; std::uint32_t qty; std::uint64_t id; std::int64_t price; };

struct Flow {
    static constexpr std::size_t kResting = 40'000;
    static constexpr std::size_t kOps = 40'000;
    std::vector<Op> build, run;
    Flow() {
        std::mt19937 rng(8);
        std::vector<std::uint64_t> live;
        std::uint64_t next = 1;
        const auto make_add = [&] {
            const Side side = rng() % 2 ? Side::buy : Side::sell;
            const auto ticks = static_cast<std::int64_t>(std::min({rng() % 15, rng() % 15, rng() % 15}));
            live.push_back(next);
            return Op{Op::add, side, static_cast<std::uint32_t>(1 + rng() % 500), next++, side == Side::buy ? 10'000 - ticks : 10'001 + ticks};
        };
        for (std::size_t i = 0; i < kResting; ++i) build.push_back(make_add());
        for (std::size_t i = 0; i < kOps; ++i) {
            const auto r = rng() % 100;
            if (r < 48) {
                run.push_back(make_add());
            } else {
                const std::size_t k = rng() % live.size();
                if (r < 95) {
                    run.push_back({Op::cancel, Side::buy, 0, live[k], 0});
                    live[k] = live.back();
                    live.pop_back();
                } else {
                    run.push_back({Op::reduce, Side::buy, 1, live[k], 0});
                }
            }
        }
    }
};

template <class Book>
void apply(Book& book, const std::vector<Op>& ops) {
    for (const Op& op : ops) {
        switch (op.kind) {
            case Op::add: book.add(op.id, op.side, op.price, op.qty); break;
            case Op::cancel: book.cancel(op.id); break;
            case Op::reduce: book.reduce(op.id, op.qty); break;
        }
    }
}

// Times only `run`, on a freshly built book each time.
template <class Book>
double time_flow(const Flow& flow, int reps) {
    double best = 1e300;
    for (int i = 0; i < reps; ++i) {
        auto book = std::make_unique<Book>();
        apply(*book, flow.build);
        best = std::min(best, jh::best_ns(1, [&] { apply(*book, flow.run); }));
        jh::do_not_optimize(book->size());
    }
    return best / static_cast<double>(flow.run.size());
}

PERF_TEST("adds and cancels near the top of the book") {
    const Flow flow;
    const double ours = time_flow<OrderBook>(flow, 5);
    const double scanning = time_flow<ScanningBook>(flow, 2);
    jh::metric("your book", ours, "ns/op");
    jh::metric("book that searches the queue", scanning, "ns/op");
    CHECK_MSG(ours * 1.5 < scanning, "less than 1.5x as fast as a book that searches the queue on every cancel");
}

PERF_TEST("best price and depth don't walk the queues") {
    OrderBook book;
    constexpr std::uint64_t n = 20'000;
    for (std::uint64_t id = 0; id < n * 2; ++id) CHECK(book.add(id, id % 2 ? Side::buy : Side::sell, id % 2 ? 100 : 101, 1));
    std::vector<std::uint32_t> qtys(n, 1);
    Level out[5];
    constexpr int calls = 1000;
    const double ours = jh::best_ns(5, [&] {
        for (int i = 0; i < calls; ++i) {
            jh::do_not_optimize(book.best_bid());
            jh::do_not_optimize(book.best_ask());
            jh::do_not_optimize(book.front(Side::buy));
            jh::do_not_optimize(book.depth(Side::sell, out));
            jh::clobber();
        }
    });
    const double sum = jh::best_ns(5, [&] {  // adding up one queue of the same length, stored contiguously
        for (int i = 0; i < calls; ++i) {
            std::uint64_t total = 0;
            for (std::uint32_t q : qtys) total += q;
            jh::do_not_optimize(total);
            jh::clobber();
        }
    });
    jh::metric("best bid, best ask, front and depth", ours / calls, "ns");
    CHECK_MSG(ours < sum, "slower than adding up a whole queue, so a query probably walks one");
}
