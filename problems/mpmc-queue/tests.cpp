#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <mutex>
#include <thread>

SAMPLE("push then pop in FIFO order") {
    MpmcQueue<int, 4> q;
    CHECK(q.try_push(1));
    CHECK(q.try_push(2));
    int x = 0;
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 1);
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 2);
}

SAMPLE("a full queue rejects a push, and an empty one rejects a pop") {
    MpmcQueue<int, 2> q;
    int x = 77;
    CHECK(!q.try_pop(x));
    CHECK_EQ(x, 77);
    CHECK(q.try_push(1));
    CHECK(q.try_push(2));
    CHECK(!q.try_push(3));
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 1);
    CHECK(q.try_push(4));
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 2);
    CHECK(q.try_pop(x));
    CHECK_EQ(x, 4);
    CHECK(!q.try_pop(x));
    CHECK_EQ(x, 4);
}

template <std::size_t Capacity> static void fill_and_drain() {
    MpmcQueue<int, Capacity> q;
    int next_in = 0, next_out = 0, x = -1;
    for (int round = 0; round < 500; ++round) {
        // A different amount each time, so that the wrap falls in different places.
        const int n = 1 + round % static_cast<int>(Capacity);
        for (int i = 0; i < n; ++i) CHECK(q.try_push(next_in++));
        if (n == static_cast<int>(Capacity)) CHECK_MSG(!q.try_push(-1), "a full queue accepted a push");
        for (int i = 0; i < n; ++i) {
            CHECK(q.try_pop(x));
            CHECK_EQ(x, next_out++);
        }
        CHECK_MSG(!q.try_pop(x), "an empty queue returned an item");
    }
}

TEST("every slot is usable, and wraparound works") {
    fill_and_drain<2>();
    fill_and_drain<8>();
    fill_and_drain<64>();
}

TEST("works with non-trivial types, and frees what is left inside") {
    MpmcQueue<std::string, 4> q;
    std::string x;
    for (int i = 0; i < 100; ++i) {
        const std::string s(100, static_cast<char>('a' + i % 26));
        CHECK(q.try_push(s));
        CHECK(q.try_pop(x));
        CHECK_EQ(x, s);
    }
    CHECK(q.try_push(std::string(200, 'z')));
}

TEST("push and pop never allocate") {
    auto q = std::make_unique<MpmcQueue<long, 1024>>();
    const auto before = jh::alloc_count();
    long x = 0;
    for (long i = 0; i < 5000; ++i) {
        CHECK(q->try_push(i));
        CHECK(q->try_pop(x));
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("the two positions don't share a cache line") {
    CHECK_MSG((sizeof(MpmcQueue<char, 2>) >= 128),
              "MpmcQueue<char, 2> is under 128 bytes, so its positions can share a cache line");
}

struct Msg { long producer, seq, check; };

template <std::size_t Capacity> static void transfer(int producers, int consumers, long per_producer) {
    auto q = std::make_unique<MpmcQueue<Msg, Capacity>>();
    // Plain counters: each message must reach exactly one consumer.
    std::vector<std::vector<int>> seen(producers, std::vector<int>(per_producer, 0));
    std::atomic<long> remaining{producers * per_producer};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    std::vector<std::thread> threads;
    for (int p = 0; p < producers; ++p)
        threads.emplace_back([&, p] {
            for (long s = 0; s < per_producer; ++s)
                while (!q->try_push({p, s, p * 1'000'003 + s})) {
                    CHECK_MSG(std::chrono::steady_clock::now() < deadline, "a producer is stuck: the queue stays full");
                    std::this_thread::yield();
                }
        });
    for (int c = 0; c < consumers; ++c)
        threads.emplace_back([&] {
            std::vector<long> last(producers, -1);
            Msg m{};
            while (remaining.load(std::memory_order_relaxed) > 0) {
                if (!q->try_pop(m)) {
                    CHECK_MSG(std::chrono::steady_clock::now() < deadline, "messages went missing");
                    std::this_thread::yield();
                    continue;
                }
                remaining.fetch_sub(1, std::memory_order_relaxed);
                CHECK_MSG(m.producer >= 0 && m.producer < producers && m.seq >= 0 && m.seq < per_producer,
                          "popped a message that was never pushed");
                CHECK_EQ(m.check, m.producer * 1'000'003 + m.seq);
                CHECK_MSG(m.seq > last[m.producer], "a consumer saw one producer's messages out of order");
                last[m.producer] = m.seq;
                ++seen[m.producer][m.seq];
            }
        });
    for (auto& t : threads) t.join();
    for (const auto& row : seen)
        for (int n : row) CHECK_EQ(n, 1);
}

THREAD_TEST("3 producers and 3 consumers, capacity 4") { transfer<4>(3, 3, 5'000); }
THREAD_TEST("3 producers and 3 consumers, capacity 1024") { transfer<1024>(3, 3, 10'000); }
THREAD_TEST("4 producers and 1 consumer") { transfer<16>(4, 1, 5'000); }
THREAD_TEST("1 producer and 4 consumers") { transfer<16>(1, 4, 15'000); }

template <class Q> static double ns_per_message(Q& q, int pairs, long per_producer) {
    return jh::best_ns(5, [&] {
        std::atomic<long> remaining{pairs * per_producer};
        std::vector<std::thread> threads;
        for (int i = 0; i < pairs; ++i) {
            threads.emplace_back([&] {
                for (long s = 0; s < per_producer; ++s)
                    while (!q.try_push(s)) std::this_thread::yield();
            });
            threads.emplace_back([&] {
                long x = 0, got = 0;
                for (;;) {
                    if (q.try_pop(x)) { ++got; continue; }
                    remaining.fetch_sub(got);
                    got = 0;
                    if (remaining.load() <= 0) return;
                    std::this_thread::yield();
                }
            });
        }
        for (auto& t : threads) t.join();
    }) / static_cast<double>(pairs * per_producer);
}

template <class T, std::size_t Capacity> class MutexQueue {
public:
    bool try_push(const T& v) {
        std::lock_guard lock(m_);
        if (tail_ - head_ == Capacity) return false;
        buf_[tail_++ % Capacity] = v;
        return true;
    }
    bool try_pop(T& out) {
        std::lock_guard lock(m_);
        if (tail_ == head_) return false;
        out = buf_[head_++ % Capacity];
        return true;
    }
private:
    std::mutex m_;
    std::size_t head_ = 0, tail_ = 0;
    T buf_[Capacity]{};
};

PERF_TEST("throughput with 2 producers and 2 consumers") {
    static MpmcQueue<long, 1024> q;
    static MutexQueue<long, 1024> baseline;
    const double ours = ns_per_message(q, 2, 300'000), theirs = ns_per_message(baseline, 2, 300'000);
    jh::metric("per message", ours, "ns");
    jh::metric("same queue with a mutex", theirs, "ns");
}
