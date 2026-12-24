#include "solution.hpp"
#include "harness.hpp"
#include <thread>

SAMPLE("each thread can take a free lock, again and again") {
    PetersonLock lock;
    for (int i = 0; i < 3; ++i) {
        lock.lock(0);
        lock.unlock(0);
        lock.lock(0);
        lock.unlock(0);
        lock.lock(1);
        lock.unlock(1);
    }
}

TEST("the second thread waits for the first") {
    PetersonLock lock;
    std::atomic<bool> entered{false};
    lock.lock(0);
    std::thread other([&] { lock.lock(1); entered = true; lock.unlock(1); });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    CHECK_MSG(!entered, "both threads hold the lock");
    lock.unlock(0);
    other.join();
}

// Runs without ThreadSanitizer, which would add barriers of its own and hide the reordering.
// The two threads arrive together each time, because that's when the reordering does harm.
TEST("never both inside, on real hardware") {
    constexpr int kRounds = 100'000;
    PetersonLock lock;
    std::atomic<int> inside{0};
    alignas(64) std::atomic<int> arrived[2] = {0, 0};
    auto run = [&](int me) {
        for (int round = 1; round <= kRounds; ++round) {
            arrived[me].store(round);
            for (int spins = 0; arrived[1 - me].load() < round; ++spins)
                if (spins > 2'000) std::this_thread::yield();
            for (int i = 0; i < (me ? round % 32 : round / 32 % 32); ++i) jh::do_not_optimize(i);  // vary the overlap
            lock.lock(me);
            CHECK_MSG(inside.fetch_add(1, std::memory_order_relaxed) == 0, "both threads were inside at once");
            for (int i = 0; i < 100; ++i) jh::do_not_optimize(i);
            inside.fetch_sub(1, std::memory_order_relaxed);
            lock.unlock(me);
        }
    };
    std::thread a(run, 0), b(run, 1);
    a.join();
    b.join();
}

THREAD_TEST("the lock publishes what was written inside") {
    PetersonLock lock;
    long total = 0;
    auto run = [&](int me) {
        for (int i = 0; i < 20'000; ++i) { lock.lock(me); ++total; lock.unlock(me); }
    };
    std::thread a(run, 0), b(run, 1);
    a.join();
    b.join();
    CHECK_EQ(total, 40'000);
}
