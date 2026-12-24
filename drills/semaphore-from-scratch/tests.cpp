#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("permits are counted") {
    Semaphore s(1);
    s.acquire();
    CHECK(!s.try_acquire());
    s.release(2);
    CHECK(s.try_acquire());
    CHECK(s.try_acquire());
    CHECK(!s.try_acquire());
}

TEST("acquire waits for another thread's release") {
    Semaphore s(0);
    std::atomic<bool> through{false};
    std::thread waiter([&] { s.acquire(); through = true; });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!through, "acquire returned without a permit");
    s.release();
    waiter.join();
    CHECK(!s.try_acquire());
}

TEST("release(3) lets three sleeping threads continue") {
    Semaphore s(0);
    std::atomic<int> through{0};
    std::vector<std::thread> waiters;
    for (int i = 0; i < 4; ++i) waiters.emplace_back([&] { s.acquire(); ++through; });
    std::this_thread::sleep_for(100ms);
    s.release(3);
    for (int i = 0; i < 200 && through < 3; ++i) std::this_thread::sleep_for(10ms);
    std::this_thread::sleep_for(20ms);
    CHECK_EQ(through.load(), 3);
    s.release();
    for (auto& w : waiters) w.join();
}

TEST("a timed acquire gives up, or succeeds early") {
    Semaphore s(0);
    auto start = std::chrono::steady_clock::now();
    CHECK(!s.try_acquire_for(60ms));
    CHECK_MSG(std::chrono::steady_clock::now() - start >= 60ms, "gave up too soon");
    std::thread other([&] { std::this_thread::sleep_for(50ms); s.release(); });
    start = std::chrono::steady_clock::now();
    CHECK(s.try_acquire_for(4000ms));
    CHECK_MSG(std::chrono::steady_clock::now() - start < 2000ms, "kept waiting although a permit was available");
    other.join();
    CHECK(!s.try_acquire());
}

static double cpu_ms() {
    timespec t{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
}

TEST("waiting threads sleep") {
    Semaphore s(0);
    std::thread waiter([&] { s.acquire(); });
    std::this_thread::sleep_for(20ms);
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    s.release();
    waiter.join();
    CHECK_MSG(used < 60, "a waiting thread used the CPU for " + std::to_string(used) + " ms out of 200");
}

TEST("a woken thread checks that the permit is still there") {
    for (int round = 0; round < 40; ++round) {
        Semaphore s(0);
        std::atomic<bool> through{false};
        std::thread waiter([&] { s.acquire(); through = true; });
        std::this_thread::sleep_for(3ms);
        s.release();
        const bool taken = s.try_acquire();  // usually wins, because the waiter is still waking up
        if (taken) {
            std::this_thread::sleep_for(3ms);
            CHECK_MSG(!through, "two threads got through on one permit");
            s.release();
        }
        waiter.join();
    }
}

THREAD_TEST("never more threads inside than permits") {
    constexpr int kPermits = 2;
    Semaphore s(kPermits);
    std::atomic<int> inside{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 6; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 4'000; ++i) {
                s.acquire();
                CHECK_MSG(inside.fetch_add(1) < kPermits, "more threads got in than there are permits");
                inside.fetch_sub(1);
                s.release();
            }
        });
    for (auto& t : threads) t.join();
}

THREAD_TEST("a permit publishes the data written before it") {
    Semaphore ready(0), free(1);
    int value = 0;
    std::thread producer([&] {
        for (int i = 1; i <= 2'000; ++i) { free.acquire(); value = i; ready.release(); }
    });
    for (int i = 1; i <= 2'000; ++i) { ready.acquire(); CHECK_EQ(value, i); free.release(); }
    producer.join();
}
