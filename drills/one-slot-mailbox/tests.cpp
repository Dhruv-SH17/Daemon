#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <memory>
#include <numeric>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("two items pass through in order") {
    MailSlot<int> slot;
    std::thread producer([&] { slot.put(1); slot.put(2); });
    CHECK_EQ(slot.take(), 1);
    CHECK_EQ(slot.take(), 2);
    producer.join();
}

struct NoDefault {
    explicit NoDefault(int v) : p(std::make_unique<int>(v)) {}
    std::unique_ptr<int> p;
};

TEST("move-only items without a default constructor") {
    MailSlot<NoDefault> slot;
    for (int i = 0; i < 3; ++i) {
        slot.put(NoDefault(i));
        CHECK_EQ(*slot.take().p, i);
    }
    slot.put(NoDefault(9));  // freed with the mailbox
}

TEST("put waits while the slot is full") {
    MailSlot<int> slot;
    slot.put(1);
    std::atomic<bool> second{false};
    std::thread producer([&] { slot.put(2); second = true; });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!second, "the second put returned while the first item was still in the slot");
    CHECK_EQ(slot.take(), 1);
    CHECK_EQ(slot.take(), 2);
    producer.join();
}

static double cpu_ms() {
    timespec t{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
}

TEST("waiting threads sleep") {
    MailSlot<int> slot;
    std::thread consumer([&] { slot.take(); });
    std::this_thread::sleep_for(20ms);
    const double before = cpu_ms();
    std::this_thread::sleep_for(200ms);
    const double used = cpu_ms() - before;
    slot.put(1);
    consumer.join();
    CHECK_MSG(used < 60, "a waiting thread used the CPU for " + std::to_string(used) + " ms out of 200");
}

THREAD_TEST("many producers and consumers, each item taken once") {
    constexpr int kThreads = 4, kEach = 4'000;
    MailSlot<int> slot;
    std::vector<std::vector<int>> got(kThreads);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] { for (int i = 0; i < kEach; ++i) slot.put(t * kEach + i); });
        threads.emplace_back([&, t] { for (int i = 0; i < kEach; ++i) got[static_cast<std::size_t>(t)].push_back(slot.take()); });
    }
    for (auto& t : threads) t.join();
    std::vector<int> all;
    for (auto& g : got) all.insert(all.end(), g.begin(), g.end());
    std::sort(all.begin(), all.end());
    for (int i = 0; i < kThreads * kEach; ++i)
        CHECK_MSG(all[static_cast<std::size_t>(i)] == i, "item " + std::to_string(i) + " was lost or taken twice");
}
