#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <chrono>
#include <cstdarg>
#include <ctime>
#include <thread>

// Replaces libc's syscall function, to count the futex calls that the lock makes.
static std::atomic<long> g_futex_calls{0};
extern "C" long syscall(long number, ...) noexcept {
    va_list ap;
    va_start(ap, number);
    long a[6];
    for (long& x : a) x = va_arg(ap, long);
    va_end(ap);
    if (number == SYS_futex) g_futex_calls.fetch_add(1, std::memory_order_relaxed);
    register long r10 asm("r10") = a[3];
    register long r8 asm("r8") = a[4];
    register long r9 asm("r9") = a[5];
    long r;
    asm volatile("syscall" : "=a"(r) : "a"(number), "D"(a[0]), "S"(a[1]), "d"(a[2]), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    if (r < 0 && r >= -4095) {
        errno = static_cast<int>(-r);
        return -1;
    }
    return r;
}

using namespace std::chrono_literals;

SAMPLE("lock, try_lock, unlock") {
    FutexLock m;
    m.lock();
    CHECK(!m.try_lock());
    m.unlock();
    CHECK(m.try_lock());
    CHECK(!m.try_lock());
    m.unlock();
}

TEST("no system calls without contention") {
    FutexLock m;
    g_futex_calls = 0;
    for (int i = 0; i < 1000; ++i) {
        m.lock();
        m.unlock();
        CHECK(m.try_lock());
        m.unlock();
    }
    CHECK_EQ(g_futex_calls.load(), 0L);
}

TEST("a waiter sleeps, and wakes when the lock is released") {
    FutexLock m;
    m.lock();
    std::atomic<bool> got{false};
    double cpu_ms = 0;
    std::thread t([&] {
        m.lock();
        got = true;
        timespec ts{};
        ::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
        cpu_ms = static_cast<double>(ts.tv_sec) * 1e3 + static_cast<double>(ts.tv_nsec) / 1e6;
        m.unlock();
    });
    std::this_thread::sleep_for(300ms);
    CHECK(!got);
    m.unlock();
    t.join();
    CHECK(got);
    CHECK_MSG(cpu_ms < 100, "the waiter used " + std::to_string(cpu_ms) + " ms of CPU while it waited 300 ms, so it was spinning");
}

TEST("every waiter gets its turn") {
    FutexLock m;
    m.lock();
    std::atomic<int> done{0};
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&] {
            m.lock();
            ++done;
            m.unlock();
        });
    std::this_thread::sleep_for(200ms);  // let them all fall asleep
    m.unlock();
    for (int i = 0; i < 300 && done < 4; ++i) std::this_thread::sleep_for(10ms);
    CHECK_MSG(done == 4, std::to_string(4 - done) + " of 4 waiters were never woken");
    for (auto& t : threads) t.join();
}

THREAD_TEST("mutual exclusion under contention") {
    FutexLock m;
    long counter = 0;  // not atomic: the lock protects it
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 10'000; ++i) {
                m.lock();
                ++counter;
                m.unlock();
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(counter, 40'000L);
}
