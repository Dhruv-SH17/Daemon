#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <thread>

SAMPLE("items come out in LIFO order") {
    LockFreeStack<int, 4> s;
    CHECK(s.try_push(1));
    CHECK(s.try_push(2));
    int x = 0;
    CHECK(s.try_pop(x));
    CHECK_EQ(x, 2);
    CHECK(s.try_push(3));
    CHECK(s.try_pop(x));
    CHECK_EQ(x, 3);
    CHECK(s.try_pop(x));
    CHECK_EQ(x, 1);
}

SAMPLE("a full stack rejects a push, and an empty one rejects a pop") {
    LockFreeStack<int, 2> s;
    int x = 77;
    CHECK(!s.try_pop(x));
    CHECK_EQ(x, 77);
    CHECK(s.try_push(1));
    CHECK(s.try_push(2));
    CHECK(!s.try_push(3));
    CHECK(s.try_pop(x));
    CHECK_EQ(x, 2);
    CHECK(s.try_push(4));
    CHECK(!s.try_push(5));
}

TEST("nodes are reused, and every one is usable") {
    LockFreeStack<int, 5> s;
    int x = 0;
    for (int round = 0; round < 1000; ++round) {
        const int n = 1 + round % 5;
        for (int i = 0; i < n; ++i) CHECK(s.try_push(round * 10 + i));
        if (n == 5) CHECK_MSG(!s.try_push(-1), "a full stack accepted a push");
        for (int i = n - 1; i >= 0; --i) {
            CHECK(s.try_pop(x));
            CHECK_EQ(x, round * 10 + i);
        }
        CHECK_MSG(!s.try_pop(x), "an empty stack returned an item");
    }
}

TEST("a capacity of 1 works") {
    LockFreeStack<int, 1> s;
    int x = 0;
    for (int i = 0; i < 100; ++i) {
        CHECK(s.try_push(i));
        CHECK(!s.try_push(-1));
        CHECK(s.try_pop(x));
        CHECK_EQ(x, i);
        CHECK(!s.try_pop(x));
    }
}

TEST("works with non-trivial types, and frees what is left inside") {
    LockFreeStack<std::string, 4> s;
    std::string x;
    for (int i = 0; i < 100; ++i) {
        const std::string v(100, static_cast<char>('a' + i % 26));
        CHECK(s.try_push(v));
        CHECK(s.try_pop(x));
        CHECK_EQ(x, v);
    }
    CHECK(s.try_push(std::string(200, 'z')));
}

TEST("push and pop never allocate") {
    auto s = std::make_unique<LockFreeStack<long, 256>>();
    const auto before = jh::alloc_count();
    long x = 0;
    for (long i = 0; i < 5000; ++i) {
        CHECK(s->try_push(i));
        CHECK(s->try_pop(x));
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

struct Msg { long id, check; };

THREAD_TEST("every item is popped exactly once") {
    static LockFreeStack<Msg, 32> s;
    constexpr int kThreads = 3;
    constexpr long kEach = 10'000;
    // Plain counters: each item must reach exactly one thread.
    static int seen[kThreads * kEach];
    std::atomic<long> remaining{kThreads * kEach};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            for (long i = 0; i < kEach; ++i) {
                const long id = t * kEach + i;
                while (!s.try_push({id, ~id})) {
                    CHECK_MSG(std::chrono::steady_clock::now() < deadline, "a push is stuck: the stack stays full");
                    std::this_thread::yield();
                }
            }
        });
        threads.emplace_back([&] {
            Msg m{};
            while (remaining.load(std::memory_order_relaxed) > 0) {
                if (!s.try_pop(m)) {
                    CHECK_MSG(std::chrono::steady_clock::now() < deadline, "items went missing");
                    std::this_thread::yield();
                    continue;
                }
                remaining.fetch_sub(1, std::memory_order_relaxed);
                CHECK_MSG(m.id >= 0 && m.id < kThreads * kEach && m.check == ~m.id, "popped a corrupted item");
                ++seen[m.id];
            }
        });
    }
    for (auto& t : threads) t.join();
    for (int n : seen) CHECK_EQ(n, 1);
}

// A few tokens circulate. Popping a token must give exclusive use of it, so the uses can be plain ints.
// Nodes are reused at once, which gives the ABA problem every chance to appear.
template <std::size_t Tokens> static void circulate(int threads_n, long rounds) {
    LockFreeStack<int, Tokens> s;
    for (int i = 0; i < static_cast<int>(Tokens); ++i) CHECK(s.try_push(i));
    std::vector<long> uses(Tokens * 16, 0);  // spread over separate cache lines
    std::vector<std::thread> threads;
    std::atomic<long> total{0};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    for (int t = 0; t < threads_n; ++t)
        threads.emplace_back([&] {
            long mine = 0;
            for (long r = 0; r < rounds; ++r) {
                int a = -1, b = -1;
                const bool got_a = s.try_pop(a), got_b = s.try_pop(b);
                for (auto [got, token] : {std::pair{got_a, a}, std::pair{got_b, b}}) {
                    if (!got) continue;
                    CHECK_MSG(token >= 0 && token < static_cast<int>(Tokens), "popped a token that was never pushed");
                    ++uses[token * 16];
                    ++mine;
                }
                CHECK_MSG(!got_a || !got_b || a != b, "one thread popped the same token twice");
                // Pushed back in the order they were popped, so the nodes change places.
                for (auto [got, token] : {std::pair{got_a, a}, std::pair{got_b, b}})
                    while (got && !s.try_push(token))
                        CHECK_MSG(std::chrono::steady_clock::now() < deadline, "a push is stuck: nodes were lost");
            }
            total.fetch_add(mine);
        });
    for (auto& t : threads) t.join();
    long sum = 0;
    for (long u : uses) sum += u;
    CHECK_MSG(sum == total.load(), "two threads used the same token at the same time");
    std::vector<bool> found(Tokens, false);
    int x = -1;
    for (std::size_t i = 0; i < Tokens; ++i) {
        CHECK_MSG(s.try_pop(x), "tokens went missing from the stack");
        CHECK_MSG(!found[x], "the stack holds the same token twice");
        found[x] = true;
    }
    CHECK_MSG(!s.try_pop(x), "the stack holds more tokens than were pushed");
}

THREAD_TEST("popping gives exclusive ownership (3 items)") { circulate<3>(4, 30'000); }
THREAD_TEST("popping gives exclusive ownership (8 items)") { circulate<8>(6, 20'000); }
