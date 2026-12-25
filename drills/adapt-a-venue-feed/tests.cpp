#include "solution.hpp"
#include "harness.hpp"

struct Recorder : BookSink {
    std::string log;
    void add(std::string_view symbol, Side side, std::int64_t cents) {
        log += std::string(symbol) + (side == Side::bid ? " bid " : " ask ") + std::to_string(cents);
    }
    void set(std::string_view symbol, Side side, std::int64_t cents, std::int64_t size) override {
        log += "[set ";
        add(symbol, side, cents);
        log += " x" + std::to_string(size) + "]";
    }
    void remove(std::string_view symbol, Side side, std::int64_t cents) override {
        log += "[remove ";
        add(symbol, side, cents);
        log += "]";
    }
};

SAMPLE("the example") {
    Recorder book;
    VendorAdapter adapter(book);
    VendorListener& vendor = adapter;
    vendor.on_level("ABC", 'B', 1.15, 200);
    vendor.on_level("ABC", 'B', 1.15, 0);
    CHECK_EQ(book.log, std::string("[set ABC bid 115 x200][remove ABC bid 115]"));
    CHECK_EQ(adapter.dropped(), 0);
}

SAMPLE("both codes for an ask") {
    Recorder book;
    VendorAdapter adapter(book);
    adapter.on_level("X", 'S', 2.5, 1);
    adapter.on_level("X", 's', 2.5, 2);
    CHECK_EQ(book.log, std::string("[set X ask 250 x1][set X ask 250 x2]"));
}

TEST("every price from -200.00 to 200.00") {
    struct Last : BookSink {
        std::int64_t cents = 0;
        void set(std::string_view, Side, std::int64_t c, std::int64_t) override { cents = c; }
        void remove(std::string_view, Side, std::int64_t c) override { cents = c; }
    } book;
    VendorAdapter adapter(book);
    for (int c = -20'000; c <= 20'000; ++c) {
        adapter.on_level("X", 'B', c / 100.0, 1);
        CHECK_EQ(book.cents, c);
        adapter.on_level("X", 'S', c * 0.01, 0);
        CHECK_EQ(book.cents, c);
    }
    adapter.on_level("X", 'B', 999'999'999.99, 1);
    CHECK_EQ(book.cents, 99'999'999'999);
}

TEST("bad messages are counted, not passed on") {
    Recorder book;
    VendorAdapter adapter(book);
    adapter.on_level("X", 'b', 1, 1);
    adapter.on_level("X", '\0', 1, 0);
    adapter.on_level("X", 'B', 1, -1);
    adapter.on_level("", 'B', 1, 1);
    adapter.on_level(nullptr, 'S', 1, 1);
    CHECK_EQ(book.log, std::string(""));
    CHECK_EQ(adapter.dropped(), 5);
}
