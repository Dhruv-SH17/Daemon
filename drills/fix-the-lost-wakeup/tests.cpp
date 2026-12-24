#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <memory>
#include <thread>
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

SAMPLE("times out, then sees an event that was set earlier") {
    Event e;
    const auto start = Clock::now();
    CHECK(!e.wait_for(50ms));
    CHECK_MSG(Clock::now() - start >= 50ms, "gave up before the timeout");
    e.set();
    CHECK(e.wait_for(5000ms));
    CHECK_MSG(Clock::now() - start < 2000ms, "slept although the event was already set");
}

TEST("set wakes every waiter") {
    Event e;
    std::vector<std::thread> waiters;
    const auto start = Clock::now();
    for (int i = 0; i < 4; ++i) waiters.emplace_back([&] { CHECK(e.wait_for(4000ms)); });
    std::this_thread::sleep_for(50ms);
    e.set();
    for (auto& w : waiters) w.join();
    CHECK_MSG(Clock::now() - start < 2000ms, "a waiter slept through set");
}

static double cpu_ms() {
    timespec t{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
}

TEST("waiting threads sleep") {
    Event e;
    std::thread waiter([&] { e.wait_for(4000ms); });
    std::this_thread::sleep_for(20ms);
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    e.set();
    waiter.join();
    CHECK_MSG(used < 60, "a waiting thread used the CPU for " + std::to_string(used) + " ms out of 200");
}

THREAD_TEST("no wakeup is lost in many close races") {
    constexpr std::size_t kRounds = 15'000;
    auto ping = std::make_unique<Event[]>(kRounds);
    auto pong = std::make_unique<Event[]>(kRounds);
    auto wait = [](Event& e) {
        const auto start = Clock::now();
        const bool set = e.wait_for(3000ms);
        CHECK_MSG(set && Clock::now() - start < 1500ms, "a waiter slept through set");
    };
    std::thread other([&] {
        for (std::size_t i = 0; i < kRounds; ++i) { wait(ping[i]); pong[i].set(); }
    });
    for (std::size_t i = 0; i < kRounds; ++i) { ping[i].set(); wait(pong[i]); }
    other.join();
}
