#include "solution.hpp"
#include "harness.hpp"
#include <thread>
using namespace std::chrono_literals;

SAMPLE("wait returns once both have counted down") {
    CountdownLatch latch(2);
    std::atomic<int> loaded{0};
    std::thread a([&] { ++loaded; latch.count_down(); });
    std::thread b([&] { std::this_thread::sleep_for(20ms); ++loaded; latch.count_down(); });
    latch.wait();
    CHECK_EQ(loaded.load(), 2);
    a.join();
    b.join();
}

TEST("waiting on an open latch returns at once") {
    CountdownLatch zero(0);
    zero.wait();
    CountdownLatch one(1);
    one.count_down();
    one.wait();
    one.wait();
}

TEST("stays shut until the last count") {
    CountdownLatch latch(3);
    std::atomic<bool> through{false};
    std::thread waiter([&] { latch.wait(); through = true; });
    latch.count_down();
    latch.count_down();
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!through, "wait returned with a count of one left");
    latch.count_down();
    waiter.join();
}

TEST("every waiter continues") {
    CountdownLatch latch(1);
    std::vector<std::thread> waiters;
    for (int i = 0; i < 5; ++i) waiters.emplace_back([&] { latch.wait(); });
    std::this_thread::sleep_for(100ms);
    latch.count_down();
    for (auto& w : waiters) w.join();
}

THREAD_TEST("earlier writes are visible after wait") {
    constexpr std::size_t kThreads = 4;
    for (int round = 0; round < 200; ++round) {
        CountdownLatch latch(static_cast<int>(kThreads));
        std::vector<int> data(kThreads);
        std::vector<std::thread> threads;
        for (std::size_t t = 0; t < kThreads; ++t)
            threads.emplace_back([&, t] {
                data[t] = round + 1;
                latch.arrive_and_wait();
                for (int d : data) CHECK_EQ(d, round + 1);
            });
        latch.wait();
        for (int d : data) CHECK_EQ(d, round + 1);
        for (auto& t : threads) t.join();
    }
}
