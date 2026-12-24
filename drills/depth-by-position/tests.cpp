#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <random>

using Prices = std::vector<std::int64_t>;
template <std::size_t D> static Prices prices(const DepthBook<D>& b, Side s) {
    Prices p;
    for (const Level& l : b.side(s)) p.push_back(l.price);
    return p;
}

SAMPLE("the example") {
    DepthBook<3> book;
    CHECK(book.apply({Action::insert, Side::buy, 0, {100, 5}}));
    CHECK(book.apply({Action::insert, Side::buy, 1, {98, 5}}));
    CHECK(book.apply({Action::insert, Side::buy, 1, {99, 7}}));
    CHECK_EQ(prices(book, Side::buy), (Prices{100, 99, 98}));
    CHECK(book.apply({Action::insert, Side::buy, 0, {101, 1}}));
    CHECK_EQ(prices(book, Side::buy), (Prices{101, 100, 99}));
    CHECK(!book.apply({Action::insert, Side::buy, 0, {90, 1}}));
    CHECK_EQ(prices(book, Side::buy), (Prices{101, 100, 99}));
}

SAMPLE("change and remove on the sell side") {
    DepthBook<4> book;
    CHECK(book.apply({Action::insert, Side::sell, 0, {10, 1}}));
    CHECK(book.apply({Action::insert, Side::sell, 1, {11, 2}}));
    CHECK(book.apply({Action::insert, Side::sell, 2, {12, 3}}));
    CHECK(book.apply({Action::change, Side::sell, 1, {11, 9}}));
    CHECK_EQ(book.side(Side::sell)[1].qty, 9u);
    CHECK(book.apply({Action::remove, Side::sell, 0, {}}));
    CHECK_EQ(prices(book, Side::sell), (Prices{11, 12}));
    CHECK(book.side(Side::buy).empty());
}

TEST("invalid updates change nothing") {
    DepthBook<3> b;
    CHECK(!b.apply({Action::remove, Side::buy, 0, {}}));
    CHECK(!b.apply({Action::change, Side::buy, 0, {1, 1}}));
    CHECK(!b.apply({Action::insert, Side::buy, 1, {1, 1}}));  // would leave a gap
    CHECK(b.apply({Action::insert, Side::buy, 0, {50, 1}}));
    CHECK(b.apply({Action::insert, Side::buy, 1, {40, 1}}));
    CHECK(!b.apply({Action::insert, Side::buy, 1, {50, 1}}));  // equal to the one above
    CHECK(!b.apply({Action::insert, Side::buy, 1, {40, 1}}));  // equal to the one below
    CHECK(!b.apply({Action::change, Side::buy, 1, {41, 1}}));
    CHECK(b.apply({Action::insert, Side::buy, 2, {30, 1}}));
    CHECK(!b.apply({Action::insert, Side::buy, 3, {20, 1}}));  // beyond the depth
    CHECK(!b.apply({Action::insert, Side::buy, SIZE_MAX, {20, 1}}));
    CHECK(!b.apply({Action::remove, Side::buy, 3, {}}));
    CHECK_EQ(prices(b, Side::buy), (Prices{50, 40, 30}));
}

TEST("inserting at each position of a full side drops the last level") {
    for (std::size_t at = 0; at < 4; ++at) {
        auto b = std::make_unique<DepthBook<4>>();
        Prices want{10, 20, 30, 40};
        for (std::size_t i = 0; i < 4; ++i) CHECK(b->apply({Action::insert, Side::sell, i, {want[i], 1}}));
        const auto px = static_cast<std::int64_t>(at * 10 + 5);
        CHECK(b->apply({Action::insert, Side::sell, at, {px, 1}}));
        want.insert(want.begin() + static_cast<std::ptrdiff_t>(at), px);
        want.pop_back();
        CHECK_EQ(prices(*b, Side::sell), want);
    }
}

TEST("matches a reference on random updates") {
    std::mt19937 rng(9);
    for (Side s : {Side::buy, Side::sell}) {
        DepthBook<5> b;
        std::vector<Level> ref;
        for (int i = 0; i < 30'000; ++i) {
            const Update u{static_cast<Action>(rng() % 3), s, rng() % 7, {static_cast<std::int64_t>(rng() % 30), static_cast<std::uint32_t>(rng() % 100 + 1)}};
            std::vector<Level> next = ref;
            bool ok = false;
            if (u.action == Action::insert && u.position <= ref.size() && u.position < 5) {
                next.insert(next.begin() + static_cast<std::ptrdiff_t>(u.position), u.level);
                ok = true;
                for (std::size_t k = 1; k < next.size(); ++k)
                    ok = ok && (s == Side::buy ? next[k - 1].price > next[k].price : next[k - 1].price < next[k].price);
                if (next.size() > 5) next.pop_back();
            } else if (u.action == Action::change && u.position < ref.size()) {
                ok = ref[u.position].price == u.level.price;
                next[u.position].qty = u.level.qty;
            } else if (u.action == Action::remove && u.position < ref.size()) {
                next.erase(next.begin() + static_cast<std::ptrdiff_t>(u.position));
                ok = true;
            }
            if (ok) ref = next;
            CHECK_EQ(b.apply(u), ok);
            const auto got = b.side(s);
            CHECK_EQ(got.size(), ref.size());
            for (std::size_t k = 0; k < ref.size(); ++k) {
                CHECK_EQ(got[k].price, ref[k].price);
                CHECK_EQ(got[k].qty, ref[k].qty);
            }
        }
    }
}
