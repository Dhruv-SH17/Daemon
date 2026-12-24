#include "solution.hpp"
#include "harness.hpp"
#include <atomic>
#include <thread>
#include <utility>

SAMPLE("records and summarises") {
    LatencyStats s;
    s.record(300);
    s.record(500);
    const Summary r = std::as_const(s).summary();
    CHECK_EQ(r.count, 2);
    CHECK_EQ(r.total, 800);
    CHECK_EQ(r.max, 500);
}

TEST("starts empty, and the maximum doesn't fall") {
    LatencyStats s;
    CHECK_EQ(s.summary().count, 0);
    CHECK_EQ(s.summary().max, 0);
    s.record(9);
    s.record(0);
    CHECK_EQ(s.summary().max, 9);
    CHECK_EQ(s.summary().total, 9);
}

THREAD_TEST("no update is lost, and every summary is consistent") {
    constexpr int kThreads = 3, kEach = 40'000;
    LatencyStats s;
    std::atomic<bool> done{false};
    std::thread reader([&] {
        while (!done.load(std::memory_order_relaxed)) {
            const Summary r = s.summary();
            CHECK_MSG(r.total == r.count * 10, "count and total come from different moments");
            CHECK_MSG(r.max == (r.count ? 10 : 0), "max comes from a different moment");
        }
    });
    std::vector<std::thread> writers;
    for (int t = 0; t < kThreads; ++t)
        writers.emplace_back([&] { for (int i = 0; i < kEach; ++i) s.record(10); });
    for (auto& w : writers) w.join();
    done.store(true, std::memory_order_relaxed);
    reader.join();
    CHECK_EQ(s.summary().count, kThreads * kEach);
}
