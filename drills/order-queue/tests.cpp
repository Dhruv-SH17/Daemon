#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <list>
#include <memory>
#include <random>

SAMPLE("the example") {
    Order a{1, 50}, b{2, 30}, c{3, 20};
    LevelQueue q;
    CHECK(q.front() == nullptr);
    q.push_back(a); q.push_back(b); q.push_back(c);
    CHECK_EQ(q.total_qty(), 100);
    CHECK_EQ(q.size(), 3);
    q.remove(b);
    q.reduce(a, 10);
    CHECK_EQ(a.qty, 40);
    CHECK(q.front() == &a);
    CHECK_EQ(q.total_qty(), 60);
    CHECK(a.next == &c);
    CHECK(c.prev == &a);
    CHECK(b.prev == nullptr && b.next == nullptr);
}

SAMPLE("an order can leave and join again at the back") {
    Order a{1, 5}, b{2, 5};
    LevelQueue q;
    q.push_back(a); q.push_back(b);
    q.remove(a);
    CHECK(q.front() == &b);
    q.push_back(a);
    CHECK(q.front() == &b);
    CHECK(b.next == &a);
    CHECK(a.next == nullptr);
}

TEST("removing the last and only orders") {
    Order a{1, 5}, b{2, 6}, c{3, 7};
    LevelQueue q;
    q.push_back(a); q.push_back(b);
    q.remove(b);     // the tail
    q.push_back(c);  // must follow a
    CHECK(a.next == &c);
    CHECK(c.prev == &a);
    CHECK_EQ(q.total_qty(), 12);
    q.remove(a);
    q.remove(c);
    CHECK(q.front() == nullptr);
    CHECK_EQ(q.size(), 0);
    CHECK_EQ(q.total_qty(), 0);
    q.push_back(b);
    CHECK(q.front() == &b);
}

TEST("the total can pass 32 bits") {
    Order a{1, 4'000'000'000u}, b{2, 4'000'000'000u};
    LevelQueue q;
    q.push_back(a); q.push_back(b);
    CHECK_EQ(q.total_qty(), 8'000'000'000ull);
}

TEST("matches a reference on random operations, without allocating") {
    constexpr std::size_t N = 64;
    auto orders = std::make_unique<Order[]>(N);
    std::vector<bool> in(N, false);
    std::list<std::size_t> ref;
    LevelQueue q;
    std::mt19937 rng(6);
    for (int step = 0; step < 20'000; ++step) {
        const std::size_t i = rng() % N;
        Order& o = orders[i];
        const bool add = !in[i];
        if (add) { o.id = i; o.qty = 1 + rng() % 100; }
        const auto before = jh::alloc_count();
        const bool cut = !add && o.qty > 1 && rng() % 2;
        if (add) q.push_back(o); else if (cut) q.reduce(o, 1); else q.remove(o);
        CHECK_EQ(jh::alloc_count() - before, 0);
        if (add) { ref.push_back(i); in[i] = true; }
        else if (!cut) { ref.remove(i); in[i] = false; }
        std::uint64_t total = 0;
        const Order* p = q.front();
        for (std::size_t k : ref) {
            CHECK(p == &orders[k]);
            total += p->qty;
            p = p->next;
        }
        CHECK(p == nullptr);
        CHECK_EQ(q.total_qty(), total);
        CHECK_EQ(q.size(), ref.size());
    }
}
