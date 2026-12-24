#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <thread>

SAMPLE("push then pop in FIFO order") {
    SpscQueue<int, 4> q;
    CHECK(q.try_push(1));
    CHECK(q.try_push(2));
    int x = 0;
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 1);
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 2);
}

SAMPLE("a full queue rejects a push") {
    SpscQueue<int, 2> q;
    CHECK(q.try_push(1));
    CHECK(q.try_push(2));
    CHECK(!q.try_push(3));
    int x = 0;
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 1);
}

SAMPLE("an empty queue rejects a pop and leaves the output alone") {
    SpscQueue<int, 2> q;
    int x = 77;
    CHECK(!q.try_pop(x));
    CHECK_EQ(x, 77);
}

TEST("every slot is usable, and wraparound works") {
    SpscQueue<int, 8> q;
    int next_in = 0, next_out = 0, x = -1;
    for (int round = 0; round < 1000; ++round) {
        for (int i = 0; i < 8; ++i) CHECK(q.try_push(next_in++));
        CHECK(!q.try_push(-1));
        CHECK_EQ(q.size(), 8);
        for (int i = 0; i < 8; ++i) {
            CHECK(q.try_pop(x));
            CHECK_EQ(x, next_out++);
        }
        CHECK(!q.try_pop(x));
        CHECK_EQ(q.size(), 0);
    }
}

TEST("works with non-trivial types") {
    SpscQueue<std::string, 4> q;
    std::string x;
    for (int i = 0; i < 100; ++i) {
        std::string s(100, static_cast<char>('a' + i % 26));
        CHECK(q.try_push(s));
        CHECK(q.try_pop(x));
        CHECK_EQ(x, s);
    }
}

TEST("push and pop never allocate") {
    auto q = std::make_unique<SpscQueue<long, 1024>>();
    const auto before = jh::alloc_count();
    long x = 0;
    for (long i = 0; i < 5000; ++i) {
        CHECK(q->try_push(i));
        CHECK(q->try_pop(x));
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("the indices don't share a cache line") {
    CHECK_MSG((sizeof(SpscQueue<char, 2>) >= 128),
              "SpscQueue<char, 2> is under 128 bytes, so its indices can share a cache line");
}

struct Msg { long a, b, c; };

THREAD_TEST("two threads transfer every message intact") {
    static SpscQueue<Msg, 16> q;
    constexpr long N = 50'000;
    std::thread producer([] {
        for (long i = 0; i < N; ++i)
            while (!q.try_push({i, i * 2, i * 3})) std::this_thread::yield();
    });
    Msg m{};
    for (long i = 0; i < N; ++i) {
        while (!q.try_pop(m)) std::this_thread::yield();
        CHECK_EQ(m.a, i);
        CHECK_EQ(m.b, i * 2);
        CHECK_EQ(m.c, i * 3);
    }
    producer.join();
}

PERF_TEST("throughput between two threads") {
    static SpscQueue<long, 1024> q;
    constexpr long N = 5'000'000;
    const double ns = jh::best_ns(3, [] {
        std::thread producer([] {
            for (long i = 0; i < N; ++i)
                while (!q.try_push(i)) {}
        });
        long x = 0;
        for (long i = 0; i < N; ++i) {
            while (!q.try_pop(x)) {}
            CHECK_EQ(x, i);
        }
        producer.join();
    });
    jh::metric("per message", ns / N, "ns");
    CHECK_MSG(ns / N < 500, "slower than 500 ns per message");
}
