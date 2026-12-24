#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <limits>
#include <thread>

SAMPLE("raises, then ignores a smaller value") {
    std::atomic<std::int64_t> max{10};
    CHECK_EQ(fetch_max(max, 25), 10);
    CHECK_EQ(max.load(), 25);
    CHECK_EQ(fetch_max(max, 7), 25);
    CHECK_EQ(max.load(), 25);
}

TEST("equal and extreme values") {
    std::atomic<std::int64_t> max{std::numeric_limits<std::int64_t>::min()};
    CHECK_EQ(fetch_max(max, -5), std::numeric_limits<std::int64_t>::min());
    CHECK_EQ(fetch_max(max, -5), -5);
    CHECK_EQ(fetch_max(max, std::numeric_limits<std::int64_t>::max()), -5);
    CHECK_EQ(max.load(), std::numeric_limits<std::int64_t>::max());
}

THREAD_TEST("the target never goes down") {
    constexpr int kThreads = 4, kRounds = 100000;
    std::atomic<std::int64_t> max{0};
    std::barrier start(kThreads);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            start.arrive_and_wait();
            for (std::int64_t i = 1; i <= kRounds; ++i) {
                const std::int64_t mine = i * kThreads + t;
                const std::int64_t before = fetch_max(max, mine);
                const std::int64_t after = max.load(std::memory_order_relaxed);
                CHECK_MSG(after >= mine && after >= before, "the maximum went down, so an update was lost");
            }
        });
    }
    for (auto& t : threads) t.join();
    CHECK_EQ(max.load(), static_cast<std::int64_t>(kRounds) * kThreads + kThreads - 1);
}
