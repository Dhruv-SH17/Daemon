#include "solution.hpp"
#include "harness.hpp"
#include <list>
#include <random>

static void check(Cache& c, std::uint64_t addr, bool write, bool hit, bool writeback) {
    const auto r = c.access(addr, write);
    CHECK_EQ(r.hit, hit);
    CHECK_EQ(r.writeback, writeback);
}

SAMPLE("one set of two lines") {
    Cache c(128, 2, 64);
    check(c, 0, true, false, false);
    check(c, 64, false, false, false);
    check(c, 0, false, true, false);
    check(c, 128, false, false, false);
    check(c, 64, false, false, true);
    CHECK_EQ(c.hits(), 1u);
    CHECK_EQ(c.misses(), 4u);
}

TEST("direct-mapped, and line 0 starts absent") {
    Cache c(256, 1, 64);
    check(c, 0, false, false, false);
    check(c, 63, false, true, false);
    check(c, 256, true, false, false);
    check(c, 0, false, false, true);
    check(c, 256, false, false, false);  // it was written back, so it comes back clean
    check(c, 0, false, false, false);
}

TEST("sets don't affect each other") {
    Cache c(4 * 2 * 64, 2, 64);
    for (std::uint64_t i = 0; i < 8; ++i) check(c, i * 64, false, false, false);
    for (std::uint64_t i = 0; i < 8; ++i) check(c, i * 64, false, true, false);
    check(c, 8 * 64, false, false, false);
    check(c, 0, false, false, false);
    check(c, 1 * 64, false, true, false);
}

TEST("12 ways: a cyclic scan of 13 lines never hits") {
    Cache fits(48 * 1024, 12, 64), thrash(48 * 1024, 12, 64);
    for (int pass = 0; pass < 10; ++pass) {
        for (std::uint64_t i = 0; i < 12; ++i) fits.access(i * 4096, false);
        for (std::uint64_t i = 0; i < 13; ++i) thrash.access(i * 4096, false);
    }
    CHECK_EQ(fits.misses(), 12u);
    CHECK_EQ(thrash.hits(), 0u);
}

TEST("random accesses match a simple model") {
    struct Line { std::uint64_t line; bool dirty; };
    std::mt19937_64 rng(7);
    for (const std::size_t ways : {1, 2, 3, 8}) {
        const std::size_t sets = 8, line = 32;
        Cache c(sets * ways * line, ways, line);
        std::vector<std::list<Line>> model(sets);  // most recent first
        std::size_t hits = 0;
        for (int i = 0; i < 20000; ++i) {
            const std::uint64_t addr = rng() % (sets * ways * line * 3);
            const bool write = rng() % 3 == 0;
            auto& set = model[addr / line % sets];
            bool hit = false, writeback = false;
            for (auto it = set.begin(); it != set.end(); ++it)
                if (it->line == addr / line) {
                    hit = true;
                    it->dirty |= write;
                    set.splice(set.begin(), set, it);
                    break;
                }
            if (!hit) {
                if (set.size() == ways) { writeback = set.back().dirty; set.pop_back(); }
                set.push_front({addr / line, write});
            }
            hits += hit;
            check(c, addr, write, hit, writeback);
        }
        CHECK_EQ(c.hits(), hits);
        CHECK_EQ(c.misses(), 20000 - hits);
    }
}
