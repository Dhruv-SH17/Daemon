#include "solution.hpp"
#include "harness.hpp"
#include <csignal>
#include <mutex>
#include <sys/mman.h>
#include <thread>

using namespace std::chrono_literals;

SAMPLE("try_lock succeeds on a free lock and fails on a held one") {
    Spinlock lock;
    CHECK(lock.try_lock());
    CHECK(!lock.try_lock());
    lock.unlock();
    CHECK(lock.try_lock());
    lock.unlock();
}

SAMPLE("works with std::lock_guard") {
    Spinlock lock;
    {
        std::lock_guard guard(lock);
        CHECK_MSG(!lock.try_lock(), "try_lock succeeded while a lock_guard held the lock");
    }
    CHECK_MSG(lock.try_lock(), "the lock was still held after the lock_guard was destroyed");
    lock.unlock();
}

TEST("lock waits until the holder unlocks") {
    Spinlock lock;
    std::atomic<bool> acquired{false};
    lock.lock();
    std::thread waiter([&] {
        lock.lock();
        acquired = true;
        lock.unlock();
    });
    std::this_thread::sleep_for(50ms);
    CHECK_MSG(!acquired, "lock() returned while another thread held the lock");
    lock.unlock();
    waiter.join();
    CHECK(acquired.load());
    CHECK(lock.try_lock());
    lock.unlock();
}

TEST("a failed try_lock leaves the lock held") {
    Spinlock lock;
    lock.lock();
    for (int i = 0; i < 100; ++i) CHECK(!lock.try_lock());
    lock.unlock();
    for (int i = 0; i < 1000; ++i) {
        CHECK_MSG(lock.try_lock(), "try_lock failed on a free lock");
        lock.unlock();
    }
}

TEST("works with unique_lock and scoped_lock") {
    Spinlock a, b;
    {
        std::unique_lock ul(a, std::try_to_lock);
        CHECK(ul.owns_lock());
        std::unique_lock second(a, std::try_to_lock);
        CHECK(!second.owns_lock());
    }
    {
        std::scoped_lock both(a, b);
        CHECK(!a.try_lock());
        CHECK(!b.try_lock());
    }
    CHECK(a.try_lock());
    CHECK(b.try_lock());
    a.unlock();
    b.unlock();
}

TEST("is small and can't be copied") {
    CHECK_MSG(sizeof(Spinlock) <= 8, "Spinlock is larger than 8 bytes");
    CHECK(!std::is_copy_constructible_v<Spinlock>);
    CHECK(!std::is_copy_assignable_v<Spinlock>);
}

// Waiting is checked by making the lock's memory read-only once the waiters are spinning. Reads still
// work, but any atomic read-modify-write faults, even one that would have failed to take the lock.
constexpr std::size_t kPage = 4096;
static void* g_page = nullptr;
static std::atomic<bool> g_wrote{false};

static void on_fault(int, siginfo_t* info, void*) {
    if (info->si_addr < g_page || info->si_addr >= static_cast<char*>(g_page) + kPage) {
        std::signal(SIGSEGV, SIG_DFL);  // a real crash: let it happen
        return;
    }
    g_wrote = true;
    ::mprotect(g_page, kPage, PROT_READ | PROT_WRITE);  // let the write go ahead when we return
}

TEST("a waiting thread only reads the lock") {
    g_page = ::mmap(nullptr, kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    CHECK(g_page != MAP_FAILED);
    struct sigaction sa {};
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    ::sigaction(SIGSEGV, &sa, nullptr);

    auto* lock = new (g_page) Spinlock;
    bool only_read = false;
    // A thread may write once as it arrives. If a slow start puts that inside the window, try again.
    for (int attempt = 0; attempt < 5 && !only_read; ++attempt) {
        std::atomic<int> started{0};
        lock->lock();
        std::vector<std::thread> waiters;
        for (int t = 0; t < 2; ++t)
            waiters.emplace_back([&] {
                started.fetch_add(1);
                lock->lock();
                lock->unlock();
            });
        while (started.load() < 2) std::this_thread::yield();
        std::this_thread::sleep_for(50ms);
        g_wrote = false;
        ::mprotect(g_page, kPage, PROT_READ);
        std::this_thread::sleep_for(50ms);
        ::mprotect(g_page, kPage, PROT_READ | PROT_WRITE);
        only_read = !g_wrote;
        lock->unlock();
        for (auto& t : waiters) t.join();
    }
    CHECK_MSG(only_read, "a thread waiting in lock() keeps attempting atomic writes: wait with plain loads instead");
    ::munmap(g_page, kPage);
}

THREAD_TEST("lock protects ordinary data") {
    Spinlock lock;
    long a = 0, b = 0;  // not atomic: the lock alone must make this safe
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 5'000; ++i) {
                std::lock_guard guard(lock);
                CHECK_EQ(a, b);
                ++a;
                ++b;
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(a, 20'000);
    CHECK_EQ(b, 20'000);
}

THREAD_TEST("try_lock protects ordinary data") {
    Spinlock lock;
    long count = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 5'000; ++i) {
                while (!lock.try_lock()) std::this_thread::yield();
                ++count;
                lock.unlock();
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(count, 20'000);
}
