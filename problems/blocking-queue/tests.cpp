#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <memory>
#include <thread>

using namespace std::chrono_literals;

SAMPLE("items come out in FIFO order") {
    BlockingQueue<int> q(4);
    CHECK(q.push(1));
    CHECK(q.push(2));
    CHECK_EQ(q.size(), 2);
    CHECK_EQ(q.pop().value_or(-1), 1);
    CHECK_EQ(q.pop().value_or(-1), 2);
    CHECK_EQ(q.size(), 0);
}

SAMPLE("close lets consumers drain what is left") {
    BlockingQueue<int> q(4);
    CHECK(q.push(1));
    CHECK(q.push(2));
    q.close();
    CHECK_MSG(!q.push(3), "push returned true on a closed queue");
    CHECK_EQ(q.pop().value_or(-1), 1);
    CHECK_EQ(q.pop().value_or(-1), 2);
    CHECK_MSG(!q.pop().has_value(), "pop returned an item from a closed, drained queue");
    CHECK_MSG(!q.pop().has_value(), "pop returned an item from a closed, drained queue");
}

SAMPLE("push waits while the queue is full") {
    BlockingQueue<int> q(1);
    std::atomic<bool> pushed{false};
    CHECK(q.push(1));
    std::thread producer([&] {
        CHECK(q.push(2));
        pushed = true;
    });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!pushed, "push returned while the queue was full");
    CHECK_EQ(q.size(), 1);
    CHECK_EQ(q.pop().value_or(-1), 1);
    producer.join();
    CHECK_EQ(q.pop().value_or(-1), 2);
}

TEST("pop waits while the queue is empty") {
    BlockingQueue<int> q(4);
    std::atomic<bool> popped{false};
    std::thread consumer([&] {
        CHECK_EQ(q.pop().value_or(-1), 7);
        popped = true;
    });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!popped, "pop returned while the queue was empty and open");
    CHECK(q.push(7));
    consumer.join();
}

TEST("close wakes every blocked consumer") {
    BlockingQueue<int> q(4);
    std::vector<std::thread> consumers;
    for (int i = 0; i < 4; ++i)
        consumers.emplace_back([&] { CHECK_MSG(!q.pop().has_value(), "pop returned an item that was never pushed"); });
    std::this_thread::sleep_for(50ms);
    q.close();
    for (auto& t : consumers) t.join();
}

TEST("close wakes every blocked producer, and their items are not added") {
    BlockingQueue<int> q(2);
    CHECK(q.push(1));
    CHECK(q.push(2));
    std::vector<std::thread> producers;
    for (int i = 0; i < 4; ++i)
        producers.emplace_back([&] { CHECK_MSG(!q.push(99), "a push blocked by a full queue returned true after close"); });
    std::this_thread::sleep_for(50ms);
    q.close();
    for (auto& t : producers) t.join();
    CHECK_EQ(q.size(), 2);
    CHECK_EQ(q.pop().value_or(-1), 1);
    CHECK_EQ(q.pop().value_or(-1), 2);
    CHECK(!q.pop().has_value());
}

TEST("close can be called twice, and on an empty queue") {
    BlockingQueue<int> q(1);
    q.close();
    q.close();
    CHECK(!q.pop().has_value());
    CHECK(!q.push(1));
    CHECK_EQ(q.size(), 0);
}

struct NoDefault {
    explicit NoDefault(int n) : value(std::make_unique<int>(n)) {}
    std::unique_ptr<int> value;
};

TEST("works with move-only types that have no default constructor") {
    BlockingQueue<NoDefault> q(3);
    for (int round = 0; round < 10; ++round) {
        for (int i = 0; i < 3; ++i) CHECK(q.push(NoDefault(i)));
        for (int i = 0; i < 3; ++i) {
            auto item = q.pop();
            CHECK(item.has_value());
            CHECK_EQ(*item->value, i);
        }
    }
    CHECK(q.push(NoDefault(9)));  // left inside: the queue must free it
}

static double cpu_ms() {
    timespec ts{};
    ::clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

TEST("blocked threads sleep instead of using the CPU") {
    BlockingQueue<int> empty(1), full(1);
    CHECK(full.push(1));
    std::thread consumer([&] { (void)empty.pop(); });
    std::thread producer([&] { (void)full.push(2); });
    std::this_thread::sleep_for(20ms);
    const double before = cpu_ms();
    std::this_thread::sleep_for(300ms);
    const double used = cpu_ms() - before;
    empty.close();
    full.close();
    consumer.join();
    producer.join();
    CHECK_MSG(used < 100, "2 blocked threads used " + jh::show(used) + " ms of CPU time in 300 ms");
}

// Slow to move, which keeps the mutex held for long enough to arrange who gets it next.
struct Slow {
    int value;
    explicit Slow(int v) : value(v) {}
    Slow(Slow&& other) : value(other.value) { std::this_thread::sleep_for(4ms); }
    Slow& operator=(Slow&& other) {
        value = other.value;
        std::this_thread::sleep_for(4ms);
        return *this;
    }
};

TEST("a woken consumer copes when another thread took the item") {
    for (int round = 0; round < 8; ++round) {
        BlockingQueue<Slow> q(4);
        int a = -1, b = -1;
        std::thread waiter([&] { if (auto x = q.pop()) a = x->value; });
        std::this_thread::sleep_for(5ms);
        std::thread thief([&] {
            std::this_thread::sleep_for(2ms);  // lands inside the push below
            if (auto x = q.pop()) b = x->value;
        });
        CHECK(q.push(Slow(1)));
        std::this_thread::sleep_for(20ms);
        CHECK(q.push(Slow(2)));
        waiter.join();
        thief.join();
        CHECK_MSG((a == 1 && b == 2) || (a == 2 && b == 1),
                  "pushed 1 and 2, but the two consumers got " + jh::show(a) + " and " + jh::show(b));
        CHECK_EQ(q.size(), 0);
    }
}

TEST("a woken producer copes when another thread took the space") {
    for (int round = 0; round < 8; ++round) {
        BlockingQueue<Slow> q(1);
        CHECK(q.push(Slow(0)));
        std::thread waiter([&] { CHECK(q.push(Slow(1))); });
        std::this_thread::sleep_for(5ms);
        std::thread thief([&] {
            std::this_thread::sleep_for(2ms);  // lands inside the pop below
            CHECK(q.push(Slow(2)));
        });
        std::vector<int> got;
        for (int i = 0; i < 3; ++i) {
            if (auto x = q.pop()) got.push_back(x->value);
            std::this_thread::sleep_for(20ms);
            CHECK_MSG(q.size() <= 1, "a queue with capacity 1 holds " + jh::show(q.size()) + " items");
        }
        waiter.join();
        thief.join();
        CHECK_MSG((got == std::vector{0, 1, 2} || got == std::vector{0, 2, 1}),
                  "pushed 0, 1 and 2, but got " + jh::show(got));
    }
}

struct Item { int producer, seq; };

static void transfer(std::size_t capacity, int producers, int consumers, int per_producer) {
    BlockingQueue<Item> q(capacity);
    // Plain counters: each item must reach exactly one consumer.
    std::vector<std::vector<int>> seen(producers, std::vector<int>(per_producer, 0));
    std::vector<std::thread> ps, cs;
    for (int c = 0; c < consumers; ++c)
        cs.emplace_back([&] {
            std::vector<int> last(producers, -1);
            while (auto item = q.pop()) {
                const auto [p, s] = *item;
                CHECK_MSG(p >= 0 && p < producers && s >= 0 && s < per_producer, "popped an item that was never pushed");
                CHECK_MSG(s > last[p], "a consumer saw one producer's items out of order");
                last[p] = s;
                ++seen[p][s];
            }
        });
    for (int p = 0; p < producers; ++p)
        ps.emplace_back([&, p] {
            for (int s = 0; s < per_producer; ++s) CHECK(q.push({p, s}));
        });
    for (auto& t : ps) t.join();
    q.close();
    for (auto& t : cs) t.join();
    for (const auto& row : seen)
        for (int n : row) CHECK_EQ(n, 1);
}

THREAD_TEST("many producers and consumers, capacity 1") { transfer(1, 4, 4, 1'500); }
THREAD_TEST("many producers and consumers, capacity 8") { transfer(8, 4, 4, 4'000); }

THREAD_TEST("close races with push and pop") {
    for (int round = 0; round < 100; ++round) {
        BlockingQueue<int> q(2);
        std::atomic<int> accepted{0}, received{0};
        std::vector<std::thread> threads;
        for (int i = 0; i < 2; ++i) {
            threads.emplace_back([&] { while (q.push(1)) accepted.fetch_add(1, std::memory_order_relaxed); });
            threads.emplace_back([&] { while (q.pop()) received.fetch_add(1, std::memory_order_relaxed); });
        }
        std::this_thread::sleep_for(100us);
        q.close();
        for (auto& t : threads) t.join();
        CHECK_EQ(received.load(), accepted.load());
    }
}
