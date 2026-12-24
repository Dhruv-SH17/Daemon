#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <ctime>
#include <functional>
#include <shared_mutex>
#include <thread>
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

// Waits up to two seconds for something that another thread is about to do.
static bool soon(const std::function<bool()>& done) {
    const auto end = Clock::now() + 2s;
    while (!done()) {
        if (Clock::now() > end) return false;
        std::this_thread::sleep_for(1ms);
    }
    return true;
}

// True once a writer is waiting. Call it while a reader is inside.
static bool writer_waits(WriterPriorityLock& lock) {
    return soon([&] {
        if (!lock.try_lock_shared()) return true;
        lock.unlock_shared();
        return false;
    });
}

SAMPLE("readers share, and a waiting writer stops new ones") {
    WriterPriorityLock lock;
    lock.lock_shared();
    CHECK(lock.try_lock_shared());
    CHECK(!lock.try_lock());
    lock.unlock_shared();
    std::atomic<bool> wrote{false};
    std::thread writer([&] { lock.lock(); wrote = true; lock.unlock(); });
    CHECK_MSG(writer_waits(lock), "try_lock_shared still succeeds although a writer is waiting");
    CHECK(!wrote);
    lock.unlock_shared();
    writer.join();
    CHECK(lock.try_lock_shared());
    lock.unlock_shared();
}

SAMPLE("a writer keeps everyone out") {
    WriterPriorityLock lock;
    CHECK(lock.try_lock());
    CHECK(!lock.try_lock());
    CHECK(!lock.try_lock_shared());
    CHECK(!lock.try_lock_for(10ms));
    lock.unlock();
    lock.lock();
    lock.unlock();
    CHECK(lock.try_lock_for(10ms));
    lock.unlock();
}

TEST("works with the standard guards") {
    WriterPriorityLock lock;
    { std::lock_guard g(lock); }
    { std::unique_lock g(lock, 5ms); CHECK(g.owns_lock()); }
    { std::shared_lock a(lock); std::shared_lock b(lock, std::try_to_lock); CHECK(b.owns_lock()); }
    CHECK(lock.try_lock());
    lock.unlock();
}

TEST("the waiting writer goes before the waiting readers") {
    for (bool first_is_reader : {true, false}) {
        WriterPriorityLock lock;
        std::vector<char> order;  // guarded by the lock for the writer, and by m for readers
        std::mutex m;
        first_is_reader ? lock.lock_shared() : lock.lock();
        std::vector<std::thread> threads;
        // With a writer inside, these readers are asleep before the second writer even arrives.
        if (!first_is_reader)
            for (int i = 0; i < 3; ++i)
                threads.emplace_back([&] { std::shared_lock g(lock); std::lock_guard l(m); order.push_back('r'); });
        std::this_thread::sleep_for(50ms);
        threads.emplace_back([&] { std::lock_guard g(lock); order.push_back('W'); });
        std::this_thread::sleep_for(50ms);
        if (first_is_reader)
            for (int i = 0; i < 3; ++i)
                threads.emplace_back([&] { std::shared_lock g(lock); std::lock_guard l(m); order.push_back('r'); });
        std::this_thread::sleep_for(50ms);
        first_is_reader ? lock.unlock_shared() : lock.unlock();
        for (auto& t : threads) t.join();
        CHECK_EQ(std::string(order.begin(), order.end()), std::string("Wrrr"));
    }
}

TEST("all waiting readers enter together after the last writer") {
    WriterPriorityLock lock;
    lock.lock();
    std::barrier all(4);
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
        readers.emplace_back([&] { std::shared_lock g(lock); all.arrive_and_wait(); });
    std::this_thread::sleep_for(80ms);
    lock.unlock();
    for (auto& r : readers) r.join();
}

TEST("several waiting writers all get their turn") {
    WriterPriorityLock lock;
    lock.lock_shared();
    int writes = 0;
    std::vector<std::thread> writers;
    for (int i = 0; i < 4; ++i) writers.emplace_back([&] { std::lock_guard g(lock); ++writes; });
    std::this_thread::sleep_for(80ms);
    lock.unlock_shared();
    for (auto& w : writers) w.join();
    CHECK_EQ(writes, 4);
}

TEST("a writer that gives up lets the readers in") {
    WriterPriorityLock lock;
    lock.lock_shared();
    std::atomic<int> timed_result{-1};
    std::thread writer([&] { timed_result = lock.try_lock_for(300ms); });
    CHECK_MSG(writer_waits(lock), "a writer in try_lock_for should hold new readers back");
    std::atomic<bool> entered{false};
    std::thread reader([&] { std::shared_lock g(lock); entered = true; });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!entered, "a reader entered although a writer was waiting");
    CHECK_MSG(soon([&] { return entered.load(); }), "the reader is still asleep after the waiting writer gave up");
    writer.join();
    reader.join();
    CHECK_EQ(timed_result.load(), 0);
    CHECK_MSG(lock.try_lock_shared(), "the lock still thinks that a writer is waiting");
    lock.unlock_shared();
    lock.unlock_shared();
    CHECK(lock.try_lock());
    lock.unlock();
}

TEST("a timed writer gets in as soon as it can") {
    WriterPriorityLock lock;
    lock.lock_shared();
    std::thread release([&] { std::this_thread::sleep_for(50ms); lock.unlock_shared(); });
    const auto start = Clock::now();
    CHECK(lock.try_lock_for(4s));
    CHECK_MSG(Clock::now() - start < 2s, "slept on although the lock was free");
    CHECK(!lock.try_lock_shared());
    lock.unlock();
    release.join();
}

TEST("downgrade never lets another writer in between") {
    WriterPriorityLock lock;
    int value = 0;
    lock.lock();
    value = 1;
    std::thread writer([&] { std::lock_guard g(lock); value = 2; });
    std::this_thread::sleep_for(80ms);
    lock.downgrade();
    CHECK_MSG(value == 1, "another writer got in during downgrade");
    CHECK_MSG(!lock.try_lock_shared(), "a writer is waiting, so a new reader should be refused");
    std::this_thread::sleep_for(30ms);
    CHECK_EQ(value, 1);
    lock.unlock_shared();
    writer.join();
    CHECK_EQ(value, 2);
}

TEST("downgrade lets waiting readers in") {
    WriterPriorityLock lock;
    lock.lock();
    std::atomic<int> entered{0};
    std::vector<std::thread> readers;
    for (int i = 0; i < 3; ++i) readers.emplace_back([&] { std::shared_lock g(lock); ++entered; });
    std::this_thread::sleep_for(50ms);
    CHECK_EQ(entered.load(), 0);
    lock.downgrade();
    CHECK_MSG(soon([&] { return entered == 3; }), "readers are still asleep after downgrade");
    CHECK(!lock.try_lock());
    lock.unlock_shared();
    for (auto& r : readers) r.join();
    CHECK(lock.try_lock());
    lock.unlock();
}

TEST("waiting threads sleep") {
    WriterPriorityLock lock;
    lock.lock();
    std::thread reader([&] { std::shared_lock g(lock); });
    std::thread writer([&] { std::lock_guard g(lock); });
    std::thread timed([&] { if (lock.try_lock_for(4s)) lock.unlock(); });
    std::this_thread::sleep_for(30ms);
    auto cpu_ms = [] {
        timespec t{};
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
        return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
    };
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    lock.unlock();
    reader.join();
    writer.join();
    timed.join();
    CHECK_MSG(used < 60, "waiting threads used the CPU for " + std::to_string(used) + " ms out of 200");
}

THREAD_TEST("readers and writers under load") {
    WriterPriorityLock lock;
    long a = 0, b = 0, timed = 0;
    std::atomic<long> timed_ok{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 2; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 2'000; ++i) {
                lock.lock();
                ++a;
                ++b;
                if (i % 4 == 0) {
                    lock.downgrade();
                    CHECK_EQ(a, b);
                    lock.unlock_shared();
                } else {
                    lock.unlock();
                }
            }
        });
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 2'000; ++i) { std::shared_lock g(lock); CHECK_EQ(a, b); }
        });
    threads.emplace_back([&] {
        for (int i = 0; i < 1'000; ++i)
            if (lock.try_lock_for(std::chrono::microseconds(i % 50))) { ++timed; ++a; ++b; lock.unlock(); ++timed_ok; }
    });
    for (auto& t : threads) t.join();
    CHECK_EQ(timed, timed_ok.load());
    CHECK_EQ(a, 4'000 + timed);
    CHECK(lock.try_lock());
    lock.unlock();
}
