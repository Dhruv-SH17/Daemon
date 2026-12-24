#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("a group of one never waits") {
    Barrier b(1);
    CHECK(b.arrive_and_wait());
    CHECK(b.arrive_and_wait());
}

SAMPLE("holds the first thread until the second arrives") {
    Barrier b(2);
    std::atomic<bool> through{false};
    bool first = true;
    std::thread t([&] { first = b.arrive_and_wait(); through = true; });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!through, "a thread went through alone");
    CHECK(b.arrive_and_wait());
    t.join();
    CHECK(!first);
}

TEST("waiting threads sleep") {
    Barrier b(2);
    std::thread t([&] { b.arrive_and_wait(); });
    std::this_thread::sleep_for(20ms);
    auto cpu_ms = [] {
        timespec ts{};
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
        return static_cast<double>(ts.tv_sec) * 1e3 + static_cast<double>(ts.tv_nsec) / 1e6;
    };
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    b.arrive_and_wait();
    t.join();
    CHECK_MSG(used < 60, "a waiting thread used the CPU for " + std::to_string(used) + " ms out of 200");
}

THREAD_TEST("many rounds, and nobody runs ahead") {
    constexpr int kThreads = 4, kRounds = 2'000;
    Barrier b(kThreads);
    std::vector<int> progress(kThreads);  // guarded only by the barrier
    std::vector<int> leaders(kRounds);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t)
        threads.emplace_back([&, t] {
            for (int r = 0; r < kRounds; ++r) {
                progress[static_cast<std::size_t>(t)] = r + 1;
                if (b.arrive_and_wait()) ++leaders[static_cast<std::size_t>(r)];
                for (int p : progress) CHECK_MSG(p == r + 1, "a thread went through before all had arrived");
                b.arrive_and_wait();
            }
        });
    for (auto& t : threads) t.join();
    for (int l : leaders) CHECK_EQ(l, 1);
}
