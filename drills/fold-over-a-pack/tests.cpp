#include "solution.hpp"
#include "harness.hpp"

SAMPLE("sum_of") {
    CHECK_EQ(sum_of(1, 2, 3), 6);
    CHECK_EQ(sum_of(1, 2.5, 3), 6.5);
    CHECK_EQ(sum_of(1, 0.5), 1.5);
    CHECK_EQ(sum_of(), 0);
}

SAMPLE("is_one_of") {
    CHECK(is_one_of('Q', 'N', 'Q'));
    CHECK(!is_one_of('X', 'N', 'Q'));
    CHECK(!is_one_of('X'));
    CHECK(is_one_of(std::string("ask"), "bid", "ask"));
}

SAMPLE("min_of") {
    CHECK_EQ(min_of(3, 1.5, 2), 1.5);
    CHECK_EQ(min_of(5), 5);
    CHECK_EQ(min_of(3, 2, 1), 1);
    CHECK_EQ(min_of(1, 2, 3), 1);
    CHECK_EQ(min_of(-1, -2.5, 7), -2.5);
}

TEST("sum_of keeps large types") {
    CHECK_EQ(sum_of(1, 4'000'000'000L), 4'000'000'001L);
    CHECK((std::is_same_v<decltype(sum_of(1, 2.0f)), float>));
    CHECK((std::is_same_v<decltype(min_of(1, 2.0)), double>));
}

TEST("push_all keeps the order") {
    std::vector<std::string> v{"start"};
    push_all(v, "bid", std::string("ask"), "last");
    CHECK_EQ(v, (std::vector<std::string>{"start", "bid", "ask", "last"}));
    push_all(v);
    CHECK_EQ(v.size(), 4);
}

struct Probe {
    static inline int copies = 0;
    Probe() = default;
    Probe(const Probe&) { ++copies; }
    Probe(Probe&&) noexcept {}
};

TEST("push_all moves rvalues and copies lvalues") {
    std::vector<Probe> v;
    v.reserve(4);
    Probe p;
    push_all(v, Probe{}, p, std::move(p));
    CHECK_EQ(v.size(), 3);
    CHECK_EQ(Probe::copies, 1);
}
