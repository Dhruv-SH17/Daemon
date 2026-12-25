#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <set>

Venue original(const Order& o) {
    Venue v = Venue::lit;
    if (o.qty > 0) {
        if (o.after_hours) {
            if (o.vip) {
                v = Venue::internal;
                if (o.qty < 100) v = Venue::reject;
            } else {
                v = Venue::auction;
            }
            if (o.market && v == Venue::auction) v = Venue::reject;
        } else {
            if (o.qty >= 10000) {
                v = Venue::dark;
                if (o.market && !o.vip) v = Venue::lit;
            } else if (o.vip) {
                v = Venue::internal;
                if (o.hidden) v = Venue::dark;
            } else if (o.hidden) {
                if (o.qty >= 500) v = Venue::dark;
            }
        }
    } else {
        v = Venue::reject;
    }
    return v;
}

const char* name(Venue v) {
    const char* names[] = {"lit", "dark", "auction", "internal", "reject"};
    return names[static_cast<int>(v)];
}
std::string show(const Order& o) {
    return "qty " + std::to_string(o.qty) + (o.market ? ", market" : "") + (o.hidden ? ", hidden" : "") + (o.vip ? ", vip" : "") + (o.after_hours ? ", after hours" : "");
}

// Every combination of the flags, with every quantity that could matter.
template <class F> void every_order(F f) {
    std::vector<long> quantities = {std::numeric_limits<long>::min(), -10'000, -1, 1'000'000, std::numeric_limits<long>::max()};
    for (long q = 0; q <= 1100; ++q) quantities.push_back(q);
    for (long q = 4990; q <= 5010; ++q) quantities.push_back(q);
    for (long q = 9900; q <= 10'100; ++q) quantities.push_back(q);
    for (long q : quantities)
        for (int bits = 0; bits < 16; ++bits) f(Order{q, (bits & 1) != 0, (bits & 2) != 0, (bits & 4) != 0, (bits & 8) != 0});
}

Router small() {
    return Router({{"empty", [](const Order& o) { return o.qty <= 0; }, Venue::reject},
                   {"vip", [](const Order& o) { return o.vip; }, Venue::internal},
                   {"big vip", [](const Order& o) { return o.vip && o.qty > 100; }, Venue::dark}}, Venue::lit);
}

SAMPLE("the first rule that matches decides") {
    const Router r = small();
    CHECK_EQ(name(r.route({.qty = 100})), std::string("lit"));
    CHECK_EQ(r.explain({.qty = 100}), std::string("otherwise"));
    CHECK_EQ(r.explain({.qty = 0, .vip = true}), std::string("empty"));
    CHECK_EQ(r.explain({.qty = 500, .vip = true}), std::string("vip"));
    CHECK_EQ(name(r.route({.qty = 500, .vip = true})), std::string("internal"));
}

SAMPLE("the standard router, on a few orders") {
    const Router r = standard_router();
    for (const Order& o : {Order{.qty = 100}, Order{.qty = 0}, Order{.qty = 600, .hidden = true}, Order{.qty = 50, .vip = true, .after_hours = true}})
        CHECK_MSG(r.route(o) == original(o), show(o) + ": the old code says " + name(original(o)) + ", and yours " + name(r.route(o)));
}

TEST("the same venue as the old code for every order") {
    const Router r = standard_router();
    every_order([&](const Order& o) {
        if (r.route(o) != original(o)) CHECK_MSG(false, show(o) + ": the old code says " + name(original(o)) + ", and yours " + name(r.route(o)));
    });
}

TEST("every standard rule decides something, and explains it") {
    const Router r = standard_router();
    std::set<std::string> seen;
    every_order([&](const Order& o) { seen.insert(r.explain(o)); });
    const std::vector<std::string> names = r.names();
    CHECK_MSG(names.size() >= 6, "standard_router has " + std::to_string(names.size()) + " rules, and needs at least 6");
    std::set<std::string> unique;
    for (const std::string& n : names) {
        CHECK_MSG(!n.empty() && n != "otherwise", "a rule is called \"" + n + "\"");
        CHECK_MSG(unique.insert(n).second, "two rules are called \"" + n + "\"");
        CHECK_MSG(seen.contains(n), "the rule \"" + n + "\" never decides an order");
    }
}

TEST("insert_before") {
    Router r = small();
    CHECK_EQ(r.insert_before("nothing", {"x", [](const Order&) { return true; }, Venue::dark}), false);
    CHECK_EQ(r.explain({.qty = 100}), std::string("otherwise"));
    CHECK_EQ(r.insert_before("otherwise", {"x", [](const Order&) { return true; }, Venue::dark}), false);
    CHECK_EQ(r.insert_before("vip", {"large vip", [](const Order& o) { return o.vip && o.qty > 100; }, Venue::auction}), true);
    CHECK_EQ(r.explain({.qty = 500, .vip = true}), std::string("large vip"));
    CHECK_EQ(name(r.route({.qty = 500, .vip = true})), std::string("auction"));
    CHECK_EQ(r.explain({.qty = 50, .vip = true}), std::string("vip"));
    CHECK_EQ(r.insert_before("empty", {"halted", [](const Order&) { return true; }, Venue::reject}), true);
    CHECK_EQ(r.explain({.qty = 0}), std::string("halted"));
    CHECK_EQ(r.names(), (std::vector<std::string>{"halted", "empty", "large vip", "vip", "big vip"}));
}

TEST("insert_before uses the first rule with that name") {
    Router r({{"a", [](const Order& o) { return o.vip; }, Venue::dark}, {"a", [](const Order&) { return true; }, Venue::lit}}, Venue::reject);
    CHECK_EQ(r.insert_before("a", {"b", [](const Order&) { return true; }, Venue::auction}), true);
    CHECK_EQ(r.names(), (std::vector<std::string>{"b", "a", "a"}));
}

TEST("no rules at all") {
    Router r({}, Venue::auction);
    CHECK_EQ(name(r.route({})), std::string("auction"));
    CHECK_EQ(r.explain({}), std::string("otherwise"));
    CHECK(r.names().empty());
    CHECK_EQ(r.insert_before("a", {"b", [](const Order&) { return true; }, Venue::lit}), false);
}

TEST("a copy is independent") {
    Router a = small();
    Router b = a;
    b.insert_before("empty", {"all", [](const Order&) { return true; }, Venue::dark});
    CHECK_EQ(a.explain({.qty = 1}), std::string("otherwise"));
    CHECK_EQ(b.explain({.qty = 1}), std::string("all"));
}
