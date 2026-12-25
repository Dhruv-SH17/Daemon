#include "solution.hpp"
#include "harness.hpp"
#include <list>

static QuoteBoard board() {
    QuoteBoard b;
    b.add({"AAPL", 100, 103});
    b.add({"MSFT", 200, 201});
    b.add({"NVDA", 300, 303});
    b.add({"a symbol too long for the small buffer", 50, 52});
    return b;
}

// Uses some stack, so that anything left there is overwritten.
[[gnu::noinline]] static void use_stack() {
    volatile long junk[256];
    for (int i = 0; i < 256; ++i) junk[i] = 1'000'000 + i;
    (void)junk[0];
}

// Never inlined, so that the parameter really has gone by the time the view is read.
[[gnu::noinline]] static auto bid_above(const QuoteBoard& b, long limit) { return b.with_bid_above(limit); }

SAMPLE("symbols, narrowest spread first") {
    const QuoteBoard b = board();
    auto view = b.symbols_by_spread();
    use_stack();
    std::vector<std::string> got;
    for (const std::string& s : view) got.push_back(s);
    CHECK_EQ(got, (std::vector<std::string>{"MSFT", "a symbol too long for the small buffer", "AAPL", "NVDA"}));
}

SAMPLE("spreads") {
    const QuoteBoard b = board();
    std::vector<long> got;
    for (long s : b.spreads()) got.push_back(s);
    CHECK_EQ(got, (std::vector<long>{3, 1, 3, 2}));
}

TEST("quotes with a bid above a limit") {
    const QuoteBoard b = board();
    auto view = bid_above(b, 100);
    use_stack();
    std::vector<std::string> got;
    for (const Quote& q : view) got.push_back(q.symbol);
    CHECK_EQ(got, (std::vector<std::string>{"MSFT", "NVDA"}));
}

TEST("two limits at once") {
    const QuoteBoard b = board();
    auto low = bid_above(b, 60), high = bid_above(b, 250);
    use_stack();
    CHECK_EQ(std::ranges::distance(low), 3);
    CHECK_EQ(std::ranges::distance(high), 1);
}

TEST("with_bid_above and spreads refer to the board's own quotes") {
    QuoteBoard b;
    b.add({"A", 10, 12});
    auto quotes = b.with_bid_above(5);
    auto again = b.with_bid_above(5);
    CHECK_MSG(&*quotes.begin() == &*again.begin(), "with_bid_above must not copy the quotes");
}

TEST("an empty board") {
    const QuoteBoard b;
    auto s = b.symbols_by_spread();
    auto q = b.with_bid_above(0);
    CHECK(s.begin() == s.end());
    CHECK(q.begin() == q.end());
}
