#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <memory>
#include <stdexcept>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("runs only the first time") {
    Once once;
    int runs = 0;
    once.call([&] { ++runs; });
    once.call([&] { ++runs; });
    CHECK_EQ(runs, 1);
}

TEST("a call that throws doesn't count") {
    Once once;
    int runs = 0;
    CHECK_THROWS_AS(once.call([&] { ++runs; throw std::runtime_error("no file"); }), std::runtime_error);
    once.call([&] { ++runs; });
    once.call([&] { ++runs; });
    CHECK_EQ(runs, 2);
}

TEST("late callers wait for the initialiser to finish") {
    Once once;
    std::atomic<bool> started{false}, finished{false};
    std::thread first([&] {
        once.call([&] { started = true; std::this_thread::sleep_for(60ms); finished = true; });
    });
    while (!started) std::this_thread::yield();
    once.call([] {});
    CHECK_MSG(finished, "call returned while the initialiser was still running");
    first.join();
}

THREAD_TEST("exactly one of several racing threads runs it") {
    for (int round = 0; round < 300; ++round) {
        Once once;
        int runs = 0;
        std::barrier start(4);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                start.arrive_and_wait();
                once.call([&] { ++runs; });
                CHECK_EQ(runs, 1);
            });
        for (auto& t : threads) t.join();
    }
}

THREAD_TEST("the fast path sees what the initialiser wrote") {
    for (int round = 0; round < 200; ++round) {
        Once once;
        std::atomic<bool> hint{false};  // relaxed, so it gives no ordering of its own
        std::unique_ptr<std::string> config;
        std::thread late([&] {
            while (!hint.load(std::memory_order_relaxed)) std::this_thread::yield();
            once.call([&] { config = std::make_unique<std::string>("late"); });
            CHECK_EQ(*config, std::string("early"));
        });
        once.call([&] { config = std::make_unique<std::string>("early"); });
        hint.store(true, std::memory_order_relaxed);
        late.join();
    }
}
