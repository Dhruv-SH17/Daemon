#include "solution.hpp"
#include "harness.hpp"

SAMPLE("the example") {
    Publisher<int> prices;
    int id = 0, calls = 0;
    id = prices.subscribe([&](int p) {
        ++calls;
        if (p > 100) prices.unsubscribe(id);
    });
    prices.publish(99);
    CHECK_EQ(prices.size(), 1u);
    prices.publish(101);
    CHECK_EQ(prices.size(), 0u);
    prices.publish(102);
    CHECK_EQ(calls, 2);
}

SAMPLE("everyone is called in order") {
    Publisher<std::string> p;
    std::string log;
    for (char c : {'a', 'b', 'c'}) p.subscribe([&log, c](const std::string& e) { log += c + e; });
    p.publish("1");
    CHECK_EQ(log, std::string("a1b1c1"));
}

TEST("unsubscribing twice, or with an unknown id") {
    Publisher<int> p;
    int calls = 0;
    const int a = p.subscribe([&](int) { ++calls; });
    const int b = p.subscribe([&](int) { calls += 10; });
    CHECK(a != b);
    p.unsubscribe(a);
    p.unsubscribe(a);
    p.unsubscribe(12345);
    CHECK_EQ(p.size(), 1u);
    const int c = p.subscribe([&](int) { calls += 100; });
    CHECK(c != a && c != b);
    p.publish(0);
    CHECK_EQ(calls, 110);
}

TEST("a callback can use its captures after it unsubscribes itself") {
    Publisher<int> p;
    std::string log, name = "a name too long for the small-string buffer";
    int id = 0;
    id = p.subscribe([&p, &log, &id, name](int) {
        p.unsubscribe(id);
        log += name;
    });
    p.subscribe([&](int) { log += "|next"; });
    p.publish(1);
    CHECK_EQ(log, name + "|next");
}

TEST("a subscriber that's removed before its turn isn't called") {
    Publisher<int> p;
    std::string log;
    int c = 0;
    const int a = p.subscribe([&](int) { log += 'a'; });
    p.subscribe([&](int) {
        log += 'b';
        p.unsubscribe(c);
        p.unsubscribe(a);
        CHECK_EQ(p.size(), 2u);
    });
    c = p.subscribe([&](int) { log += 'c'; });
    p.subscribe([&](int) { log += 'd'; });
    p.publish(1);
    CHECK_EQ(log, std::string("abd"));
    p.publish(1);
    CHECK_EQ(log, std::string("abdbd"));
}

TEST("new subscribers wait for the next event") {
    Publisher<int> p;
    std::string log;
    bool added = false;
    p.subscribe([&, name = std::string("a name too long for the small-string buffer")](int) {
        if (!added) for (int i = 0; i < 100; ++i) p.subscribe([&](int) { log += 'n'; });
        added = true;
        log += name.substr(0, 1);
    });
    p.publish(1);
    CHECK_EQ(log, std::string("a"));
    CHECK_EQ(p.size(), 101u);
    p.publish(1);
    CHECK_EQ(log, "aa" + std::string(100, 'n'));
}

TEST("removed as soon as it's added") {
    Publisher<int> p;
    int calls = 0;
    p.subscribe([&](int) { p.unsubscribe(p.subscribe([&](int) { ++calls; })); });
    p.publish(1);
    p.publish(1);
    CHECK_EQ(calls, 0);
    CHECK_EQ(p.size(), 1u);
}
