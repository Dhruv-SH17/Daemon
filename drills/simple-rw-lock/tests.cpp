#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <shared_mutex>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("two readers are inside together") {
    RwLock lock;
    std::barrier both(2);
    auto reader = [&] {
        std::shared_lock guard(lock);
        both.arrive_and_wait();  // hangs unless both readers are inside
    };
    std::thread a(reader), b(reader);
    a.join();
    b.join();
}

SAMPLE("a writer keeps readers and writers out") {
    RwLock lock;
    std::atomic<int> entered{0};
    lock.lock();
    std::thread r([&] { std::shared_lock guard(lock); ++entered; });
    std::thread w([&] { std::unique_lock guard(lock); ++entered; });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(entered == 0, "another thread entered while a writer was inside");
    lock.unlock();
    r.join();
    w.join();
    CHECK_EQ(entered.load(), 2);
}

TEST("a writer waits for the last reader") {
    RwLock lock;
    lock.lock_shared();
    lock.lock_shared();
    std::atomic<bool> entered{false};
    std::thread w([&] { std::unique_lock guard(lock); entered = true; });
    std::this_thread::sleep_for(30ms);
    lock.unlock_shared();
    std::this_thread::sleep_for(30ms);
    CHECK_MSG(!entered, "a writer entered while a reader was still inside");
    lock.unlock_shared();
    w.join();
}

TEST("a waiting writer doesn't hold readers back") {
    RwLock lock;
    lock.lock_shared();
    std::thread w([&] { std::unique_lock guard(lock); });
    std::this_thread::sleep_for(50ms);
    std::thread r([&] { std::shared_lock guard(lock); });
    r.join();
    lock.unlock_shared();
    w.join();
}

TEST("all waiting readers enter when a writer leaves") {
    RwLock lock;
    lock.lock();
    std::barrier all(4);
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
        readers.emplace_back([&] { std::shared_lock guard(lock); all.arrive_and_wait(); });
    std::this_thread::sleep_for(100ms);
    lock.unlock();
    for (auto& r : readers) r.join();
}

THREAD_TEST("readers never see a half-finished write") {
    RwLock lock;
    long a = 0, b = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < 2; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 3'000; ++i) { std::unique_lock guard(lock); ++a; ++b; }
        });
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 3'000; ++i) { std::shared_lock guard(lock); CHECK_EQ(a, b); }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(a, 6'000);
}
