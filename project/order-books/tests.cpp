#include "solution.hpp"
#include "harness.hpp"
#include "exchange.hpp"
#include "feed_handler.hpp"
#include <map>
#include <random>

static std::string text(const Bbo& b) {
    return "bid " + std::to_string(b.bid) + " x " + std::to_string(b.bid_qty) + ", ask " + std::to_string(b.ask) + " x " + std::to_string(b.ask_qty);
}
#define CHECK_BBO(books, i, want) CHECK_EQ(text((books).bbo(i)), std::string(want))

SAMPLE("the example: best prices") {
    Books books(2);
    CHECK(books.valid(0));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 0 x 0");
    CHECK_EQ(books.on(AddOrder{0, 1, 501, Side::buy, 10, 99}), true);
    CHECK_EQ(books.on(AddOrder{0, 2, 502, Side::buy, 5, 98}), false);
    CHECK_EQ(books.on(AddOrder{0, 3, 503, Side::sell, 7, 101}), true);
    CHECK_BBO(books, 0, "bid 99 x 10, ask 101 x 7");
    CHECK_EQ(books.on(Execute{0, 4, 501, 4}), true);
    CHECK_BBO(books, 0, "bid 99 x 6, ask 101 x 7");
    CHECK_EQ(books.on(Delete{0, 5, 501}), true);
    CHECK_BBO(books, 0, "bid 98 x 5, ask 101 x 7");
    CHECK_BBO(books, 1, "bid 0 x 0, ask 0 x 0");
    CHECK_EQ(books.orders(), 2);
}

SAMPLE("the example: a gap, then a refresh") {
    Books books(2);
    books.on(AddOrder{0, 1, 502, Side::buy, 5, 98});
    books.on(AddOrder{0, 1, 503, Side::sell, 7, 101});
    books.invalidate();
    CHECK(!books.valid(0));
    CHECK(!books.valid(1));
    CHECK_EQ(books.on(RefreshBegin{0, 6}), false);
    CHECK_EQ(books.on(AddOrder{0, 6, 503, Side::sell, 7, 101}), false);
    CHECK_EQ(books.on(RefreshEnd{0, 6}), true);
    CHECK(books.valid(0));
    CHECK(!books.valid(1));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 101 x 7");
}

TEST("levels add up, and disappear when empty") {
    Books books(1);
    CHECK(books.on(AddOrder{0, 1, 1, Side::sell, 5, 100}));
    CHECK(books.on(AddOrder{0, 1, 2, Side::sell, 6, 100}));
    CHECK(!books.on(AddOrder{0, 1, 3, Side::sell, 7, 103}));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 100 x 11");
    CHECK(books.on(Reduce{0, 1, 1, 2}));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 100 x 9");
    CHECK(!books.on(Reduce{0, 1, 3, 1}));
    CHECK(books.on(Execute{0, 1, 1, 3}));
    CHECK(books.on(Reduce{0, 1, 2, 6}));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 103 x 6");
    CHECK_EQ(books.orders(), 1);
    CHECK(books.on(Delete{0, 1, 3}));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 0 x 0");
    CHECK_EQ(books.orders(), 0);
}

TEST("ignored messages change nothing") {
    Books books(2);
    CHECK(books.on(AddOrder{0, 1, 1, Side::buy, 5, 100}));
    CHECK(!books.on(AddOrder{2, 1, 2, Side::buy, 5, 100}));
    CHECK(!books.on(AddOrder{65535, 1, 2, Side::buy, 5, 100}));
    CHECK(!books.on(AddOrder{0, 1, 2, Side::buy, 0, 200}));
    CHECK(!books.on(AddOrder{0, 1, 2, Side::buy, -5, 200}));
    CHECK(!books.on(AddOrder{0, 1, 1, Side::buy, 9, 200}));  // the id is in use
    CHECK(!books.on(AddOrder{1, 1, 1, Side::buy, 9, 200}));  // also in another book
    CHECK(!books.on(Execute{0, 1, 2, 1}));
    CHECK(!books.on(Reduce{0, 1, 2, 1}));
    CHECK(!books.on(Delete{0, 1, 2}));
    CHECK(!books.on(Execute{0, 1, 1, 0}));
    CHECK(!books.on(Reduce{0, 1, 1, -3}));
    CHECK(!books.on(RefreshBegin{2, 1}));
    CHECK(!books.on(RefreshEnd{2, 1}));
    CHECK_BBO(books, 0, "bid 100 x 5, ask 0 x 0");
    CHECK_BBO(books, 1, "bid 0 x 0, ask 0 x 0");
    CHECK_EQ(books.orders(), 1);
}

TEST("taking more than is left removes the order, and its id can be used again") {
    Books books(1);
    books.on(AddOrder{0, 1, 1, Side::buy, 5, 100});
    books.on(AddOrder{0, 1, 2, Side::buy, 4, 100});
    CHECK(books.on(Execute{0, 1, 1, 2'000'000'000}));
    CHECK_BBO(books, 0, "bid 100 x 4, ask 0 x 0");
    CHECK(books.on(AddOrder{0, 1, 1, Side::sell, 3, 105}));
    CHECK_BBO(books, 0, "bid 100 x 4, ask 105 x 3");
}

TEST("negative prices, and totals beyond 32 bits") {
    Books books(1);
    CHECK(books.on(AddOrder{0, 1, 1, Side::buy, 5, -10}));
    CHECK(books.on(AddOrder{0, 1, 2, Side::buy, 6, -3}));
    CHECK(books.on(AddOrder{0, 1, 3, Side::sell, 1, 0}));
    CHECK_BBO(books, 0, "bid -3 x 6, ask 0 x 1");
    for (std::uint64_t id = 10; id < 14; ++id) CHECK(books.on(AddOrder{0, 1, id, Side::sell, 2'000'000'000, -1}));
    CHECK_BBO(books, 0, "bid -3 x 6, ask -1 x 8000000000");
}

TEST("a refresh forgets one book and its ids") {
    Books books(2);
    books.on(AddOrder{0, 1, 1, Side::buy, 5, 100});
    books.on(AddOrder{0, 1, 2, Side::sell, 5, 110});
    books.on(AddOrder{1, 1, 3, Side::buy, 5, 200});
    CHECK(books.on(RefreshBegin{0, 2}));  // it was valid
    CHECK(!books.valid(0));
    CHECK(books.valid(1));
    CHECK_BBO(books, 0, "bid 0 x 0, ask 0 x 0");
    CHECK_EQ(books.orders(), 1);
    CHECK(!books.on(AddOrder{0, 2, 1, Side::buy, 4, 99}));
    CHECK_BBO(books, 0, "bid 99 x 4, ask 0 x 0");
    CHECK(books.on(Execute{1, 2, 3, 1}));  // another book, in the middle of the refresh
    CHECK(!books.on(Delete{0, 2, 2}));
    CHECK(books.on(RefreshEnd{0, 2}));
    CHECK(books.valid(0));
    CHECK(!books.on(RefreshEnd{0, 2}));
    CHECK(books.on(Delete{0, 3, 1}));
    CHECK_BBO(books, 1, "bid 200 x 4, ask 0 x 0");
    CHECK_EQ(books.orders(), 1);
}

TEST("a refresh with a gap in it doesn't count") {
    Books books(2);
    books.invalidate();
    CHECK(!books.on(RefreshEnd{0, 1}));  // its beginning was lost
    CHECK(!books.valid(0));
    CHECK(!books.on(RefreshBegin{0, 2}));
    books.on(AddOrder{0, 2, 1, Side::buy, 5, 100});
    books.invalidate();
    CHECK(!books.on(RefreshEnd{0, 2}));
    CHECK_MSG(!books.valid(0), "packets were lost during the refresh, but the book became valid");
    CHECK(!books.on(RefreshBegin{0, 3}));
    CHECK(!books.on(AddOrder{0, 3, 9, Side::buy, 5, 101}));
    CHECK(!books.on(RefreshBegin{0, 4}));  // starts again
    CHECK(!books.on(AddOrder{0, 4, 1, Side::buy, 5, 100}));
    CHECK(books.on(RefreshEnd{0, 4}));
    CHECK_BBO(books, 0, "bid 100 x 5, ask 0 x 0");
    CHECK(!books.valid(1));
}

TEST("an invalid book still follows the messages") {
    Books books(1);
    books.on(AddOrder{0, 1, 1, Side::buy, 5, 100});
    books.invalidate();
    CHECK_BBO(books, 0, "bid 100 x 5, ask 0 x 0");
    CHECK(!books.on(AddOrder{0, 1, 2, Side::buy, 7, 101}));
    CHECK_BBO(books, 0, "bid 101 x 7, ask 0 x 0");
    CHECK(!books.on(Reduce{0, 1, 2, 3}));
    CHECK(!books.on(Delete{0, 1, 1}));
    CHECK_BBO(books, 0, "bid 101 x 4, ask 0 x 0");
    CHECK_EQ(books.orders(), 1);
}

// Works everything out from a plain list of orders.
struct Model {
    struct Order { Instrument i; Side side; std::int64_t qty; Price price; };
    std::map<std::uint64_t, Order> orders;
    std::vector<int> valid, refreshing;
    explicit Model(std::size_t n) : valid(n, 1), refreshing(n, 0) {}

    Bbo bbo(Instrument i) const {
        Bbo b;
        for (const auto& [id, o] : orders) {
            if (o.i != i) continue;
            Price& p = o.side == Side::buy ? b.bid : b.ask;
            std::int64_t& q = o.side == Side::buy ? b.bid_qty : b.ask_qty;
            if (q == 0 || (o.side == Side::buy ? o.price > p : o.price < p)) p = o.price, q = 0;
            if (o.price == p) q += o.qty;
        }
        return b;
    }
    template <class F> bool changes(Instrument i, F f) {
        const Bbo before = bbo(i);
        f();
        return valid[i] && !(bbo(i) == before);
    }
    bool take(Instrument i, std::uint64_t id, Qty qty) {
        return changes(i, [&] {
            const auto it = orders.find(id);
            if (it != orders.end() && qty > 0 && (it->second.qty -= qty) <= 0) orders.erase(it);
        });
    }
};

TEST("random messages match a simple model") {
    std::mt19937 rng(1);
    for (int round = 0; round < 10; ++round) {
        constexpr Instrument kInstruments = 3;
        Books books(kInstruments);
        Model model(kInstruments);
        const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
        for (int step = 0; step < 2000; ++step) {
            Instrument i = static_cast<Instrument>(pick(kInstruments));
            const std::uint64_t id = static_cast<std::uint64_t>(pick(60));
            const auto known = model.orders.find(id);
            const Qty qty = static_cast<Qty>(pick(12)) - 1;
            const int what = pick(100);
            bool got = false, want = false;
            if (what < 50) {
                const AddOrder m{i, 1, id, pick(2) ? Side::buy : Side::sell, qty, pick(9) - 4};
                got = books.on(m);
                want = model.changes(i, [&] { if (qty > 0) model.orders.emplace(id, Model::Order{i, m.side, qty, m.price}); });
            } else if (what < 94) {
                if (known != model.orders.end()) i = known->second.i;
                if (what < 65) got = books.on(Execute{i, 1, id, qty}), want = model.take(i, id, qty);
                else if (what < 80) got = books.on(Reduce{i, 1, id, qty}), want = model.take(i, id, qty);
                else got = books.on(Delete{i, 1, id}), want = model.take(i, id, 1000);
            } else if (what < 96) {
                got = books.on(RefreshBegin{i, 1}), want = model.valid[i];
                std::erase_if(model.orders, [&](const auto& e) { return e.second.i == i; });
                model.valid[i] = 0, model.refreshing[i] = 1;
            } else if (what < 99) {
                got = books.on(RefreshEnd{i, 1}), want = model.refreshing[i];
                if (model.refreshing[i]) model.valid[i] = 1, model.refreshing[i] = 0;
            } else {
                books.invalidate();
                for (Instrument k = 0; k < kInstruments; ++k) model.valid[k] = model.refreshing[k] = 0;
            }
            CHECK_MSG(got == want, "step " + std::to_string(step) + ": on returned " + jh::show(got));
            for (Instrument k = 0; k < kInstruments; ++k) {
                CHECK_EQ(text(books.bbo(k)), text(model.bbo(k)));
                CHECK_EQ(books.valid(k), model.valid[k] == 1);
            }
            CHECK_EQ(books.orders(), model.orders.size());
        }
    }
}

TEST("100,000 orders in one book") {
    Books books(1);
    constexpr std::uint64_t kOrders = 100'000;
    for (std::uint64_t id = 0; id < kOrders; ++id) {
        const auto away = static_cast<Price>(id % 20'000);
        books.on(id % 2 ? AddOrder{0, 1, id, Side::buy, 3, 50'000 - away} : AddOrder{0, 1, id, Side::sell, 3, 50'001 + away});
    }
    CHECK_EQ(books.orders(), kOrders);
    for (std::uint64_t id = 0; id < kOrders; ++id) {  // from the best price outwards, five times over
        books.on(Execute{0, 2, id, 1});
        books.on(Delete{0, 2, id});
    }
    CHECK_EQ(books.orders(), 0);
    CHECK_BBO(books, 0, "bid 0 x 0, ask 0 x 0");
}

// Connects the feed handler to the books, as the whole system will.
struct Market {
    Books books;
    int gaps = 0;
    template <class M> void on(const M& m) { books.on(m); }
    void on_gap() { books.invalidate(), ++gaps; }
};

TEST("agrees with the simulated exchange, through lost packets") {
    std::mt19937 rng(2);
    for (unsigned seed = 1; seed <= 3; ++seed) {
        SimExchange exchange(seed, 3);
        Market market{Books(3)};
        FeedHandler<Market> feed(market);
        int checked = 0, invalid = 0;
        for (std::uint64_t n = 1; n <= 6000; ++n) {
            const auto p = exchange.next_packet(n);
            if (rng() % 200 == 0) continue;  // lost on both lines
            feed.on_packet(p);
            if (feed.waiting()) feed.give_up();
            for (Instrument i = 0; i < 3; ++i) {
                if (!market.books.valid(i)) { ++invalid; continue; }
                ++checked;
                CHECK_EQ(text(market.books.bbo(i)), text(exchange.bbo(i)));
            }
        }
        CHECK(market.gaps > 5);
        CHECK_MSG(checked > 3000 && invalid > 100, "valid " + std::to_string(checked) + " times and invalid " + std::to_string(invalid) + " times: books should recover after a refresh");
    }
}
