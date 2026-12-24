#include "solution.hpp"
#include "harness.hpp"

SAMPLE("a call") {
    Payoff* c = make_call(100);
    CHECK(c != nullptr);
    CHECK_EQ(value(c, 110), 10.0);
    CHECK_EQ(value(c, 90), 0.0);
    destroy(c);
}

SAMPLE("a forward") {
    Payoff* f = make_forward(100);
    CHECK(f != nullptr);
    CHECK_EQ(value(f, 110), 10.0);
    CHECK_EQ(value(f, 90), -10.0);
    destroy(f);
}

TEST("one table per class") {
    Payoff *c1 = make_call(1), *c2 = make_call(2), *f1 = make_forward(1), *f2 = make_forward(2);
    CHECK(c1 && c2 && f1 && f2);
    CHECK(c1->table == c2->table);
    CHECK(f1->table == f2->table);
    CHECK(c1->table != f1->table);
    CHECK_EQ(value(c2, 10), 8.0);
    CHECK_EQ(value(c1, 10), 9.0);
    for (Payoff* p : {c1, c2, f1, f2}) destroy(p);
}

struct Digital : Payoff {
    std::string name = "a payoff that owns memory, so it must be destroyed as its real type";
    static inline int destroyed = 0;
};
constexpr PayoffTable kDigitalTable{
    [](const Payoff*, double spot) { return spot > 50 ? 1.0 : 0.0; },
    [](Payoff* self) { ++Digital::destroyed; delete static_cast<Digital*>(self); }};

TEST("works for a type defined elsewhere") {
    auto* d = new Digital;
    d->table = &kDigitalTable;
    CHECK_EQ(value(d, 60), 1.0);
    CHECK_EQ(value(d, 40), 0.0);
    destroy(d);
    CHECK_EQ(Digital::destroyed, 1);
}

TEST("destroying null does nothing") { destroy(nullptr); }
