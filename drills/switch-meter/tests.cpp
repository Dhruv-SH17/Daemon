#include "solution.hpp"
#include "harness.hpp"
#include <chrono>
#include <sched.h>
#include <thread>

using Clock = std::chrono::steady_clock;
static void spin_for(std::chrono::milliseconds d) {
    const auto end = Clock::now() + d;
    while (Clock::now() < end) {}
}

SAMPLE("each sleep is a voluntary switch") {
    int calls = 0;
    Switches s = count_switches([&] {
        ++calls;
        for (int i = 0; i < 5; ++i) ::usleep(1000);
    });
    CHECK_EQ(calls, 1);
    CHECK_MSG(s.voluntary >= 5 && s.voluntary < 50, "voluntary was " + std::to_string(s.voluntary) + ", expected about 5");
}

TEST("switches made before the call don't count") {
    for (int i = 0; i < 50; ++i) ::usleep(200);
    Switches s = count_switches([] {});
    CHECK_MSG(s.voluntary < 10, "voluntary was " + std::to_string(s.voluntary) + " for an empty function");
}

TEST("another thread's switches don't count") {
    std::atomic<bool> stop{false};
    std::thread sleeper([&] { while (!stop) ::usleep(200); });
    Switches s = count_switches([] { spin_for(std::chrono::milliseconds(100)); });
    stop = true;
    sleeper.join();
    CHECK_MSG(s.voluntary < 10, "voluntary was " + std::to_string(s.voluntary) + " for a loop that never blocks");
}

TEST("sharing a core causes involuntary switches") {
    cpu_set_t all, one;
    CPU_ZERO(&one);
    ::sched_getaffinity(0, sizeof all, &all);
    int cpu = 0;
    while (!CPU_ISSET(cpu, &all)) ++cpu;
    CPU_SET(cpu, &one);
    ::sched_setaffinity(0, sizeof one, &one);  // the new thread inherits this mask
    std::atomic<bool> stop{false};
    std::thread rival([&] { while (!stop) {} });
    Switches s = count_switches([] { spin_for(std::chrono::milliseconds(300)); });
    stop = true;
    rival.join();
    CHECK_MSG(s.involuntary >= 3, "involuntary was " + std::to_string(s.involuntary) + " with two busy threads on one core");
}
