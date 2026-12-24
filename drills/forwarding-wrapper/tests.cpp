#include "solution.hpp"
#include "harness.hpp"
#include <stdexcept>

struct Probe {
    int copies = 0, moves = 0;
    Probe() = default;
    Probe(const Probe& o) : copies(o.copies + 1), moves(o.moves) {}
    Probe(Probe&& o) noexcept : copies(o.copies), moves(o.moves + 1) {}
};

SAMPLE("a returned reference is still a reference") {
    long calls = 0;
    std::vector<int> v{1, 2, 3};
    auto first = [](auto&& x) -> int& { return x[0]; };
    auto&& slot = counted_call(calls, first, v);
    slot = 9;
    CHECK_EQ(v[0], 9);
    CHECK_EQ(calls, 1);
    CHECK((std::is_same_v<decltype(counted_call(calls, first, v)), int&>));
}

SAMPLE("lvalues are passed as lvalues") {
    long calls = 0;
    std::string venue(50, 'v');
    auto take = [](auto&& s) {
        std::string mine = std::forward<decltype(s)>(s);
        return mine.size();
    };
    CHECK_EQ(counted_call(calls, take, venue), 50);
    CHECK_EQ(venue.size(), 50);
    CHECK_EQ(counted_call(calls, take, std::move(venue)), 50);
    CHECK_EQ(venue.size(), 0);
    CHECK_EQ(calls, 2);
}

TEST("the wrapper adds no copies or moves") {
    long calls = 0;
    auto look = [](auto&& p) { return p.copies * 10 + p.moves; };
    Probe p;
    CHECK_EQ(counted_call(calls, look, p), 0);
    CHECK_EQ(counted_call(calls, look, Probe{}), 0);
    const Probe c;
    CHECK_EQ(counted_call(calls, look, c), 0);
}

TEST("void functions, and functions with no arguments") {
    long calls = 0;
    int runs = 0;
    counted_call(calls, [&] { ++runs; });
    CHECK_EQ(runs, 1);
    CHECK_EQ(calls, 1);
}

TEST("values are returned as values") {
    long calls = 0;
    auto make = [](int n) { return std::string(static_cast<std::size_t>(n), 'x'); };
    CHECK((std::is_same_v<decltype(counted_call(calls, make, 3)), std::string>));
    CHECK_EQ(counted_call(calls, make, 3), std::string("xxx"));
}

TEST("a call that throws still counts") {
    long calls = 0;
    CHECK_THROWS_AS(counted_call(calls, [](int) { throw std::runtime_error("x"); }, 1), std::runtime_error);
    CHECK_EQ(calls, 1);
}
