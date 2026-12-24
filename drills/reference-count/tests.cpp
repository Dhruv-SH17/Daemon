#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <thread>

SAMPLE("the last release returns true") {
    RefCount refs;
    CHECK_EQ(refs.count(), 1);
    refs.add();
    CHECK_EQ(refs.count(), 2);
    CHECK(!refs.release());
    CHECK(refs.release());
}

TEST("many references") {
    RefCount refs;
    for (int i = 0; i < 100; ++i) refs.add();
    for (int i = 0; i < 100; ++i) CHECK(!refs.release());
    CHECK(refs.release());
}

struct Object {
    explicit Object(int n) : touched(static_cast<std::size_t>(n)) {}
    RefCount refs;
    std::vector<int> touched;
};

THREAD_TEST("the last of several threads can destroy the object") {
    constexpr int kThreads = 4;
    std::atomic<int> destroyed{0};
    constexpr int kRounds = 500;
    for (int round = 0; round < kRounds; ++round) {
        auto* object = new Object(kThreads);
        for (int t = 1; t < kThreads; ++t) object->refs.add();
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([object, t, &destroyed] {
                object->touched[static_cast<std::size_t>(t)] = 1;
                if (!object->refs.release()) return;
                for (int x : object->touched) CHECK_EQ(x, 1);
                delete object;
                destroyed.fetch_add(1);
            });
        for (auto& t : threads) t.join();
    }
    CHECK_EQ(destroyed.load(), kRounds);
}

THREAD_TEST("exactly one of several racing releases is the last") {
    constexpr int kThreads = 4, kRounds = 8'000;
    std::vector<RefCount> refs(kRounds);
    std::vector<std::atomic<int>> winners(kRounds);
    for (RefCount& r : refs)
        for (int t = 1; t < kThreads; ++t) r.add();
    std::barrier start(kThreads);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t)
        threads.emplace_back([&] {
            for (std::size_t i = 0; i < kRounds; ++i) {
                start.arrive_and_wait();
                if (refs[i].release()) winners[i].fetch_add(1, std::memory_order_relaxed);
            }
        });
    for (auto& t : threads) t.join();
    for (auto& w : winners) CHECK_MSG(w == 1, std::to_string(w.load()) + " threads were told that they were last");
}

THREAD_TEST("concurrent adds and releases balance out") {
    RefCount refs;
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 20'000; ++i) {
                refs.add();
                CHECK_MSG(!refs.release(), "release returned true while another owner remained");
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(refs.count(), 1);
}
