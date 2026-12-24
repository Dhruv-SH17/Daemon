#include "solution.hpp"
#include "harness.hpp"
#include <thread>

struct Order : RefCounted {
    static inline std::atomic<int> live{0};
    std::vector<int> fills;
    int qty = 0;
    Order() { ++live; }
    ~Order() { --live; }
};
using Ptr = IntrusivePtr<Order>;

SAMPLE("copies share one count") {
    {
        Ptr a(new Order);
        CHECK_EQ(a->ref_count(), 1);
        Ptr b = a;
        CHECK_EQ(a->ref_count(), 2);
        CHECK(a.get() == b.get());
        a = Ptr();
        CHECK(!a);
        CHECK_EQ(b->ref_count(), 1);
        CHECK_EQ(Order::live.load(), 1);
    }
    CHECK_EQ(Order::live.load(), 0);
}

SAMPLE("a move leaves the count alone") {
    Ptr a(new Order);
    Ptr b = std::move(a);
    CHECK(!a);
    CHECK_EQ(b->ref_count(), 1);
}

TEST("self-assignment changes nothing") {
    Ptr a(new Order);
    a->qty = 5;
    Ptr& same = a;
    a = same;
    CHECK_EQ(a->qty, 5);
    CHECK_EQ(a->ref_count(), 1);
    a = std::move(same);
    CHECK(static_cast<bool>(a));
    CHECK_EQ(a->qty, 5);
    CHECK_EQ(a->ref_count(), 1);
}

TEST("assignment drops the old object") {
    Ptr a(new Order), b(new Order);
    a = b;
    CHECK_EQ(Order::live.load(), 1);
    CHECK_EQ(b->ref_count(), 2);
    b = std::move(a);
    CHECK_EQ(b->ref_count(), 1);
}

TEST("null pointers") {
    Ptr a, b = a, c(nullptr);
    a = b;
    b = std::move(c);
    CHECK(!a);
    CHECK(!b);
}

TEST("a raw pointer can be wrapped again") {
    Ptr a(new Order);
    Ptr b(a.get());  // safe here, unlike with shared_ptr
    CHECK_EQ(a->ref_count(), 2);
}

TEST("no bigger than a raw pointer") { CHECK_EQ(sizeof(Ptr), sizeof(void*)); }

THREAD_TEST("owners on several threads") {
    for (int round = 0; round < 200; ++round) {
        Ptr p(new Order);
        p->fills.assign(4, 0);
        std::vector<std::thread> threads;
        for (std::size_t t = 0; t < 4; ++t)
            threads.emplace_back([mine = p, t]() mutable {
                for (int i = 0; i < 20; ++i) { Ptr copy = mine; copy->fills[t] += 1; }
                mine = Ptr();
            });
        p = Ptr();  // one of the threads will delete the order
        for (auto& t : threads) t.join();
    }
    CHECK_EQ(Order::live.load(), 0);
}
