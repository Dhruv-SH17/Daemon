#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <thread>
using namespace std::chrono_literals;

static std::vector<int> rotate(int n, int rounds) {
    TurnTaker turns(n);
    std::vector<int> order;
    std::vector<std::thread> threads;
    for (int id = n - 1; id >= 0; --id)
        threads.emplace_back([&, id] {
            for (int i = 0; i < rounds; ++i) turns.take_turn(id, [&] { order.push_back(id); });
        });
    for (auto& t : threads) t.join();
    return order;
}

SAMPLE("three threads, two rounds") {
    CHECK_EQ(rotate(3, 2), (std::vector<int>{0, 1, 2, 0, 1, 2}));
}

TEST("one thread") {
    CHECK_EQ(rotate(1, 3), (std::vector<int>{0, 0, 0}));
}

TEST("a thread that comes early waits, asleep") {
    TurnTaker turns(2);
    std::atomic<bool> acted{false};
    std::thread one([&] { turns.take_turn(1, [&] { acted = true; }); });
    std::this_thread::sleep_for(20ms);
    auto cpu_ms = [] {
        timespec t{};
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
        return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
    };
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    CHECK_MSG(!acted, "thread 1 acted before thread 0");
    turns.take_turn(0, [] {});
    one.join();
    CHECK_MSG(used < 60, "a waiting thread used the CPU for " + std::to_string(used) + " ms out of 200");
}

THREAD_TEST("strict rotation under load") {
    constexpr int kThreads = 5, kRounds = 400;
    const auto order = rotate(kThreads, kRounds);
    CHECK_EQ(order.size(), kThreads * kRounds);
    for (std::size_t i = 0; i < order.size(); ++i) CHECK_EQ(order[i], static_cast<int>(i % kThreads));
}
