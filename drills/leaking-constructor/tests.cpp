#include "solution.hpp"
#include "harness.hpp"

SAMPLE("opens both, then closes both in reverse") {
    Gateway g;
    {
        Session s(g);
        CHECK_EQ(s.order_id(), 1);
        CHECK_EQ(s.quote_id(), 2);
        CHECK_EQ(g.open, 2);
    }
    CHECK_EQ(g.open, 0);
    CHECK_EQ(g.closed, (std::vector<int>{2, 1}));
}

SAMPLE("the second connect is refused") {
    Gateway g;
    g.connects_left = 1;
    CHECK_THROWS_AS(Session(g), std::runtime_error);
    CHECK_EQ(g.open, 0);
    CHECK_EQ(g.closed, (std::vector<int>{1}));
}

TEST("the first connect is refused") {
    Gateway g;
    g.connects_left = 0;
    CHECK_THROWS_AS(Session(g), std::runtime_error);
    CHECK_EQ(g.open, 0);
    CHECK(g.closed.empty());
}

TEST("can't be copied") {
    CHECK(!std::is_copy_constructible_v<Session>);
    CHECK(!std::is_copy_assignable_v<Session>);
}
