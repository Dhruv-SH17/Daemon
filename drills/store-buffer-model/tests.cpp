#include "solution.hpp"
#include "harness.hpp"
#include <set>

static std::string text(const Memory& mem) {
    std::string s;
    for (auto [var, value] : mem) s += std::string(1, var) + "=" + std::to_string(value) + " ";
    return s;
}

SAMPLE("both cores can read 0") {
    Memory mem;
    Core c1(mem), c2(mem);
    c1.store('x', 1);
    c2.store('y', 1);
    CHECK_EQ(c1.load('y'), 0);
    CHECK_EQ(c2.load('x'), 0);
    CHECK_EQ(c1.load('x'), 1);
    c1.fence();
    CHECK_EQ(c2.load('x'), 1);
}

TEST("a load sees this core's newest store") {
    Memory mem{{'x', 9}};
    Core c(mem);
    CHECK_EQ(c.load('x'), 9);
    c.store('x', 1);
    c.store('y', 5);
    c.store('x', 2);
    CHECK_EQ(c.load('x'), 2);
    CHECK_EQ(mem['x'], 9);
    CHECK(c.drain_one());
    CHECK_EQ(mem['x'], 1);
    CHECK_EQ(c.load('x'), 2);
}

TEST("stores drain oldest first, and only when asked") {
    Memory mem;
    Core c(mem);
    CHECK(!c.drain_one());
    c.store('a', 1);
    c.store('b', 2);
    CHECK_EQ(c.load('z'), 0);
    CHECK_MSG(mem.empty(), "store or load changed shared memory");
    CHECK(c.drain_one());
    CHECK_EQ(text(mem), "a=1 ");
    CHECK(c.drain_one());
    CHECK_EQ(text(mem), "a=1 b=2 ");
    CHECK(!c.drain_one());
}

TEST("exchange drains first, then acts on memory") {
    Memory mem;
    Core c(mem);
    c.store('a', 1);
    c.store('x', 3);
    CHECK_EQ(c.exchange('x', 4), 3);
    CHECK_EQ(text(mem), "a=1 x=4 ");
    CHECK_EQ(c.load('x'), 4);
    CHECK(!c.drain_one());
    CHECK_EQ(c.exchange('q', 7), 0);
    CHECK_EQ(mem['q'], 7);
}

// Runs every interleaving of: store own, load other, and a drain at any time.
static std::set<std::pair<int, int>> outcomes(bool use_exchange) {
    std::set<std::pair<int, int>> seen;
    for (int steps = 0; steps < 729; ++steps) {  // six steps, each either core or a drain of both
        Memory mem;
        Core core[2] = {Core(mem), Core(mem)};
        int pc[2] = {0, 0}, r[2] = {-1, -1};
        auto step = [&](int i) {
            const char own = i ? 'y' : 'x', other = i ? 'x' : 'y';
            if (pc[i] == 0) use_exchange ? (void)core[i].exchange(own, 1) : core[i].store(own, 1);
            if (pc[i] == 1) r[i] = core[i].load(other);
            ++pc[i];
        };
        for (int s = steps, k = 0; k < 6; ++k, s /= 3) {
            if (s % 3 == 2) { core[0].drain_one(); core[1].drain_one(); }
            else step(s % 3);
        }
        if (pc[0] >= 2 && pc[1] >= 2) seen.insert({r[0], r[1]});
    }
    return seen;
}

TEST("the litmus test: plain stores allow 0 and 0, exchanges don't") {
    CHECK_MSG(outcomes(false).contains({0, 0}), "plain stores should allow both loads to return 0");
    CHECK_MSG(outcomes(false).contains({1, 1}), "both loads should also be able to return 1");
    CHECK_MSG(!outcomes(true).contains({0, 0}), "with exchange, both loads can't return 0");
    CHECK_EQ(outcomes(true).size(), 3);
}
