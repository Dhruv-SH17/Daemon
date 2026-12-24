#include "solution.hpp"
#include "harness.hpp"
#include <list>
#include <random>
#include <utility>

SAMPLE("two entries, two processes") {
    Tlb t(2);
    CHECK_EQ(t.access(1, 0x1000), false);
    CHECK_EQ(t.access(1, 0x1FF8), true);
    CHECK_EQ(t.access(2, 0x1000), false);
    CHECK_EQ(t.size(), 2u);
    CHECK_EQ(t.access(1, 0x5000), false);
    CHECK_EQ(t.access(2, 0x1000), true);
    CHECK_EQ(t.access(1, 0x1000), false);
}

TEST("a hit makes an entry recent") {
    Tlb t(3);
    for (std::uint64_t p : {1, 2, 3}) t.access(0, p << 12);
    CHECK(t.access(0, 1 << 12));
    t.access(0, 4 << 12);  // evicts page 2
    CHECK(t.access(0, 1 << 12));
    CHECK(t.access(0, 3 << 12));
    CHECK(!t.access(0, 2 << 12));
}

TEST("invalidate takes any address in the page") {
    Tlb t(4);
    t.access(1, 0x3000);
    t.access(2, 0x3000);
    t.invalidate(1, 0x3ABC);
    t.invalidate(1, 0x9000);  // not there
    CHECK_EQ(t.size(), 1u);
    CHECK(t.access(2, 0x3000));
    CHECK(!t.access(1, 0x3000));
}

TEST("flush removes one process only") {
    Tlb t(4);
    t.access(1, 0x1000);
    t.access(2, 0x1000);
    t.access(1, 0x2000);
    t.access(2, 0x2000);
    t.flush(1);
    CHECK_EQ(t.size(), 2u);
    CHECK(t.access(2, 0x1000));
    CHECK(t.access(2, 0x2000));
    CHECK(!t.access(1, 0x1000));
}

TEST("page 0, the highest page, and a single entry") {
    Tlb t(1);
    CHECK(!t.access(0, 0));
    CHECK(t.access(0, 4095));
    CHECK(!t.access(0, ~std::uint64_t{0}));
    CHECK(t.access(0, ~std::uint64_t{0} - 4095));
    CHECK_EQ(t.size(), 1u);
}

TEST("random operations match a simple model") {
    std::mt19937_64 rng(4);
    Tlb t(16);
    std::list<std::pair<int, std::uint64_t>> model;  // most recent first
    for (int i = 0; i < 50000; ++i) {
        const auto asid = static_cast<std::uint16_t>(rng() % 3);
        const std::uint64_t va = rng() % (10 * 4096);
        const std::pair<int, std::uint64_t> key{asid, va / 4096};
        const auto op = rng() % 100;
        if (op == 0) {
            t.flush(asid);
            model.remove_if([&](const auto& e) { return e.first == asid; });
        } else if (op < 5) {
            t.invalidate(asid, va);
            model.remove(key);
        } else {
            const std::size_t before = model.size();
            model.remove(key);
            const bool hit = model.size() != before;
            model.push_front(key);
            if (model.size() > 16) model.pop_back();
            CHECK_EQ(t.access(asid, va), hit);
        }
        CHECK_EQ(t.size(), model.size());
    }
}
