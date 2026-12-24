#include "solution.hpp"
#include "harness.hpp"
#include <random>

namespace {

std::string number(std::int64_t v) { return std::to_string(v); }

std::string show(const Position& p) { return number(p.qty) + " cash " + number(p.cash); }

}  // namespace

SAMPLE("the example") {
    Blotter b;
    CHECK(b.on_message("N|1|RATES|ZN|B|100|11025") == Reply::ok);
    CHECK(b.on_message("N|2|RATES|ZN|S|40|11050") == Reply::ok);
    CHECK(b.on_message("C|1|90|11025") == Reply::ok);
    CHECK_EQ(b.position("RATES", "ZN").qty, 50);
    CHECK_EQ(b.position("RATES", "ZN").cash, 40 * 11050 - 90 * 11025);
    CHECK(b.on_message("B|2") == Reply::ok);
    CHECK_EQ(b.report(), "RATES ZN 90 cash -992250\nbusted 2\n");
}

SAMPLE("moving a trade to another book") {
    Blotter b;
    b.on_message("N|1|RATES|ZN|B|10|100");
    CHECK(b.on_message("M|1|MACRO") == Reply::ok);
    CHECK_EQ(b.position("RATES", "ZN").qty, 0);
    CHECK_EQ(b.position("MACRO", "ZN").qty, 10);
    CHECK_EQ(b.live_trades("RATES"), 0);
    CHECK_EQ(b.live_trades("MACRO"), 1);
}

SAMPLE("a rejected correction changes nothing") {
    Blotter b(Limits{.max_qty = 1000, .max_price = 50'000, .max_notional = 10'000'000});
    b.on_message("N|1|EQ|MSFT|B|100|41000");
    CHECK(b.on_message("C|1|2000|41000") == Reply::over_limit);
    CHECK_EQ(b.trade(1)->qty, 100);
    CHECK_EQ(b.position("EQ", "MSFT").qty, 100);
    CHECK(b.on_message("C|1|200|41000") == Reply::ok);
    CHECK_EQ(b.position("EQ", "MSFT").qty, 200);
}

TEST("bad messages") {
    Blotter b;
    b.on_message("N|1|A|X|B|1|1");
    for (const char* line : {"", "N", "N|2|A|X|B|1", "N|2|A|X|B|1|1|1", "N|x|A|X|B|1|1", "N|2||X|B|1|1", "N|2|A||B|1|1", "N|2|A|X|C|1|1", "N|2|A|X|B|1.5|1",
                             "C|1|1", "C|1|a|1", "M|1|", "M|1", "B|", "B|1|1", "R|-1", "Z|1", "P|X|0", "P||5", "P|X", "P|X|1x"})
        CHECK_MSG(b.on_message(line) == Reply::malformed, std::string("should be malformed: ") + line);
    CHECK(b.on_message("N|1|A|X|B|5|5") == Reply::duplicate);
    CHECK(b.on_message("N|2|A|X|B|0|5") == Reply::over_limit);
    CHECK(b.on_message("C|9|1|1") == Reply::unknown_trade);
    CHECK(b.on_message("M|9|B") == Reply::unknown_trade);
    CHECK(b.on_message("B|9") == Reply::unknown_trade);
    CHECK(b.on_message("R|9") == Reply::unknown_trade);
    CHECK(b.on_message("C|1|1|1") == Reply::no_change);
    CHECK(b.on_message("M|1|A") == Reply::no_change);
    CHECK(b.on_message("R|1") == Reply::no_change);
    CHECK_EQ(b.report(), "A X 1 cash -1\n");
    CHECK_EQ(b.live_trades("A"), 1);
}

TEST("each limit applies to new trades and corrections alike") {
    const Limits limits{.max_qty = 100, .max_price = 5000, .max_notional = 200'000};
    struct Case {
        std::int64_t qty, price;
        bool ok;
    };
    for (const auto& [qty, price, ok] : {Case{100, 2000, true}, Case{100, 2001, false}, Case{101, 10, false}, Case{40, 5000, true}, Case{1, 5001, false},
                                         Case{41, 5000, false}, Case{-1, 10, false}, Case{10, -1, false}, Case{0, 10, false}, Case{10, 0, false}}) {
        Blotter b(limits);
        const Reply want = ok ? Reply::ok : Reply::over_limit;
        CHECK_MSG(b.on_message("N|1|A|X|B|" + number(qty) + "|" + number(price)) == want, "a new trade of " + number(qty) + " at " + number(price));
        b.on_message("N|2|A|X|B|7|7");
        CHECK_MSG(b.on_message("C|2|" + number(qty) + "|" + number(price)) == want, "a correction to " + number(qty) + " at " + number(price));
    }
}

TEST("a busted trade can be corrected and moved, but doesn't count") {
    Blotter b;
    b.on_message("N|1|A|X|B|10|100");
    b.on_message("N|2|A|X|B|1|100");
    b.on_message("B|1");
    CHECK(b.on_message("B|1") == Reply::no_change);
    CHECK(b.on_message("C|1|20|100") == Reply::ok);
    CHECK_EQ(show(b.position("A", "X")), "1 cash -100");
    CHECK(b.on_message("M|1|B") == Reply::ok);
    CHECK_EQ(show(b.position("A", "X")), "1 cash -100");
    CHECK_EQ(show(b.position("B", "X")), "0 cash 0");
    CHECK_EQ(b.live_trades("A"), 1);
    CHECK_EQ(b.live_trades("B"), 0);
    CHECK(b.on_message("R|1") == Reply::ok);
    CHECK_EQ(show(b.position("B", "X")), "20 cash -2000");
    CHECK_EQ(b.live_trades("B"), 1);
}

TEST("profit and the largest trades") {
    Blotter b;
    b.on_message("N|1|A|X|B|10|100");
    b.on_message("N|2|A|Y|S|5|200");
    b.on_message("N|3|B|X|B|50|100");
    CHECK_EQ(b.profit("A"), 0);
    b.on_message("P|X|110");
    b.on_message("P|Y|190");
    CHECK_EQ(b.profit("A"), 150);
    CHECK_EQ(b.profit("B"), 500);
    CHECK_EQ(b.profit("C"), 0);
    CHECK_EQ(b.priced_symbols(), (std::vector<std::string>{"X", "Y"}));
    CHECK_EQ(show(b.desk_position("X")), "60 cash -6000");
    CHECK_EQ(show(b.desk_position("Z")), "0 cash 0");
    std::vector<std::uint64_t> ids;
    for (const Trade& t : b.largest(2)) ids.push_back(t.id);
    CHECK_EQ(ids, (std::vector<std::uint64_t>{3, 1}));
    CHECK_EQ(b.largest(9).size(), 3);
}

TEST("after any messages, the positions are the sum of the trades") {
    std::mt19937 rng(2);
    const Limits limits{.max_qty = 50, .max_price = 80, .max_notional = 3000};
    for (int round = 0; round < 40; ++round) {
        Blotter b(limits);
        std::map<std::uint64_t, Trade> model;
        const auto book = [&] { return std::string(1, static_cast<char>('A' + rng() % 3)); };
        const auto fits = [&](std::int64_t q, std::int64_t p) { return q > 0 && p > 0 && q <= 50 && p <= 80 && q * p <= 3000; };
        for (int i = 0; i < 300; ++i) {
            const std::uint64_t id = rng() % 20;
            const auto it = model.find(id);
            const bool exists = it != model.end();
            const std::int64_t qty = rng() % 60, price = rng() % 90;
            const std::string name = book(), start = "|" + std::to_string(id);
            std::string line;
            Reply want = Reply::ok;
            switch (rng() % 5) {
                case 0: {
                    const bool buy = rng() % 2;
                    const std::string symbol(1, static_cast<char>('X' + rng() % 2));
                    line = "N" + start + "|" + name + "|" + symbol + (buy ? "|B|" : "|S|") + number(qty) + "|" + number(price);
                    if (!fits(qty, price)) want = Reply::over_limit;
                    else if (exists) want = Reply::duplicate;
                    else model[id] = {id, name, symbol, buy ? Side::buy : Side::sell, qty, price, false};
                    break;
                }
                case 1:
                    line = "C" + start + "|" + number(qty) + "|" + number(price);
                    if (!exists) want = Reply::unknown_trade;
                    else if (it->second.qty == qty && it->second.price == price) want = Reply::no_change;
                    else if (!fits(qty, price)) want = Reply::over_limit;
                    else it->second.qty = qty, it->second.price = price;
                    break;
                case 2:
                    line = "M" + start + "|" + name;
                    if (!exists) want = Reply::unknown_trade;
                    else if (it->second.book == name) want = Reply::no_change;
                    else it->second.book = name;
                    break;
                default: {
                    const bool bust = rng() % 2;
                    line = (bust ? "B" : "R") + start;
                    if (!exists) want = Reply::unknown_trade;
                    else if (it->second.busted == bust) want = Reply::no_change;
                    else it->second.busted = bust;
                }
            }
            CHECK_MSG(b.on_message(line) == want, "the wrong reply to " + line);
            for (const std::string k : {"A", "B", "C"}) {
                std::size_t live = 0;
                for (const std::string symbol : {"X", "Y"}) {
                    Position p;
                    for (const auto& [n, t] : model) {
                        if (t.busted || t.book != k || t.symbol != symbol) continue;
                        const std::int64_t q = t.side == Side::buy ? t.qty : -t.qty;
                        p.qty += q, p.cash -= q * t.price, ++live;
                    }
                    CHECK_MSG(b.position(k, symbol) == p, "the position in " + symbol + " of book " + k + " is wrong after " + line);
                }
                CHECK_MSG(b.live_trades(k) == live, "the number of live trades of book " + k + " is wrong after " + line);
            }
            if (exists) CHECK(*b.trade(id) == model[id]);
        }
    }
}
