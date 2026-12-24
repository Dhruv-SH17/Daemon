#include "solution.hpp"
#include "harness.hpp"
#include <ctime>
#include <latch>
#include <memory>
#include <set>

using namespace std::chrono_literals;

// Waits for the result, but fails with a message instead of hanging or using an invalid future.
template <class T> static T result(std::future<T> f) {
    CHECK_MSG(f.valid(), "submit returned an invalid future");
    CHECK_MSG(f.wait_for(4s) == std::future_status::ready, "a task didn't finish within 4 seconds");
    return f.get();
}

SAMPLE("submit returns a future for the result") {
    ThreadPool pool(2);
    auto a = pool.submit([] { return 6 * 7; });
    auto b = pool.submit([] { return std::string("hello"); });
    CHECK_EQ(result(std::move(a)), 42);
    CHECK_EQ(result(std::move(b)), "hello");
}

SAMPLE("an exception reaches the caller through the future") {
    ThreadPool pool(1);
    auto bad = pool.submit([]() -> int { throw std::out_of_range("no such order"); });
    auto good = pool.submit([] { return 1; });
    try {
        result(std::move(bad));
        CHECK_MSG(false, "get() didn't throw");
    } catch (const std::out_of_range& e) {
        CHECK_EQ(std::string(e.what()), "no such order");
    }
    CHECK_EQ(result(std::move(good)), 1);  // the worker survived
}

SAMPLE("shutdown runs what was accepted, then refuses more") {
    ThreadPool pool(1);
    std::atomic<int> ran{0};
    for (int i = 0; i < 20; ++i)
        pool.submit([&] {
            std::this_thread::sleep_for(1ms);
            ran.fetch_add(1);
        });
    pool.shutdown();
    CHECK_EQ(ran.load(), 20);
    CHECK_THROWS_AS(pool.submit([] {}), std::runtime_error);
    pool.shutdown();  // no effect
    CHECK_EQ(ran.load(), 20);
}

TEST("accepts move-only tasks and move-only results") {
    ThreadPool pool(2);
    auto sum = pool.submit([p = std::make_unique<int>(41)] { return *p + 1; });
    CHECK_EQ(result(std::move(sum)), 42);
    auto ptr = pool.submit([p = std::make_unique<int>(5)]() mutable { return std::move(p); });
    const std::unique_ptr<int> back = result(std::move(ptr));
    CHECK(back != nullptr);
    CHECK_EQ(*back, 5);
}

static int free_function() { return 9; }

TEST("accepts void and reference results, lvalues and function pointers") {
    ThreadPool pool(2);
    int target = 1;
    auto ref = pool.submit([&]() -> int& { return target; });
    CHECK_EQ(&ref.get(), &target);

    std::atomic<bool> ran{false};
    auto v = pool.submit([&] { ran = true; });
    CHECK((std::is_same_v<decltype(v), std::future<void>>));
    result(std::move(v));
    CHECK(ran.load());

    const auto named = [s = std::string(50, 'x')] { return s.size(); };
    CHECK_EQ(result(pool.submit(named)), 50);
    CHECK_EQ(result(pool.submit(named)), 50);  // submitting an lvalue copies it
    CHECK_EQ(result(pool.submit(free_function)), 9);
    CHECK_EQ(result(pool.submit(&free_function)), 9);
}

TEST("a pool of N threads runs N tasks at the same time") {
    constexpr int N = 4;
    ThreadPool pool(N);
    std::latch all_running(N);  // each task waits here for the others
    std::vector<std::future<std::thread::id>> futures;
    for (int i = 0; i < N; ++i)
        futures.push_back(pool.submit([&] {
            all_running.arrive_and_wait();
            return std::this_thread::get_id();
        }));
    std::set<std::thread::id> ids;
    for (auto& f : futures) ids.insert(result(std::move(f)));
    CHECK_EQ(ids.size(), N);
    CHECK_MSG(!ids.contains(std::this_thread::get_id()), "a task ran on the thread that submitted it");
}

TEST("one thread starts tasks in the order they were submitted") {
    ThreadPool pool(1);
    std::vector<int> order;
    for (int i = 0; i < 100; ++i) pool.submit([&, i] { order.push_back(i); });
    pool.shutdown();
    CHECK_EQ(order.size(), 100);
    for (int i = 0; i < 100; ++i) CHECK_EQ(order[i], i);
}

TEST("a task can submit another task") {
    ThreadPool pool(1);
    std::future<int> inner;
    auto outer = pool.submit([&] { inner = pool.submit([] { return 3; }); });
    result(std::move(outer));
    CHECK_EQ(result(std::move(inner)), 3);
}

TEST("the destructor runs every accepted task") {
    std::atomic<int> ran{0};
    std::vector<std::future<void>> futures;
    {
        ThreadPool pool(2);
        for (int i = 0; i < 50; ++i)
            futures.push_back(pool.submit([&] {
                std::this_thread::sleep_for(500us);
                ran.fetch_add(1);
            }));
    }
    CHECK_EQ(ran.load(), 50);
    for (auto& f : futures) f.get();  // throws if a task was dropped
}

TEST("dropping a future doesn't wait for the task") {
    ThreadPool pool(1);
    std::atomic<bool> release{false}, done{false};
    { auto f = pool.submit([&] { while (!release) std::this_thread::sleep_for(1ms); done = true; }); }
    CHECK_MSG(!done, "the future's destructor waited for the task");
    release = true;
    pool.shutdown();
    CHECK(done.load());
}

TEST("shutdown with idle workers, and zero threads") {
    {
        ThreadPool pool(4);
        std::this_thread::sleep_for(20ms);  // let every worker go to sleep
        pool.shutdown();
        CHECK_THROWS_AS(pool.submit([] {}), std::runtime_error);
    }
    { ThreadPool pool(3); }
    CHECK_THROWS_AS(ThreadPool(0), std::invalid_argument);
}

TEST("a second caller of shutdown also waits for the tasks") {
    ThreadPool pool(1);
    std::atomic<bool> done{false};
    pool.submit([&] {
        std::this_thread::sleep_for(100ms);
        done = true;
    });
    std::thread first([&] { pool.shutdown(); });
    std::this_thread::sleep_for(30ms);
    pool.shutdown();
    CHECK_MSG(done, "shutdown returned while an accepted task was still running");
    first.join();
}

static double cpu_ms() {
    timespec ts{};
    ::clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

TEST("idle workers sleep instead of using the CPU") {
    ThreadPool pool(2);
    result(pool.submit([] {}));
    std::this_thread::sleep_for(20ms);
    const double before = cpu_ms();
    std::this_thread::sleep_for(300ms);
    const double used = cpu_ms() - before;
    CHECK_MSG(used < 100, "2 idle workers used " + jh::show(used) + " ms of CPU time in 300 ms");
}

THREAD_TEST("many threads submit at once") {
    ThreadPool pool(4);
    std::vector<std::thread> submitters;
    for (int t = 0; t < 4; ++t)
        submitters.emplace_back([&, t] {
            std::vector<std::future<long>> futures;
            for (long i = 0; i < 1'000; ++i) {
                auto data = std::make_unique<long>(t * 1'000'000 + i);  // handed over without other synchronisation
                futures.push_back(pool.submit([p = std::move(data)] { return *p * 2; }));
            }
            for (long i = 0; i < 1'000; ++i) CHECK_EQ(futures[i].get(), (t * 1'000'000 + i) * 2);
        });
    for (auto& t : submitters) t.join();
}

THREAD_TEST("shutdown races with submit: each task is refused or run") {
    for (int round = 0; round < 40; ++round) {
        ThreadPool pool(2);
        std::atomic<int> ran{0}, accepted{0};
        std::vector<std::thread> submitters;
        for (int t = 0; t < 3; ++t)
            submitters.emplace_back([&] {
                std::vector<std::future<void>> futures;
                try {
                    for (;;) {
                        futures.push_back(pool.submit([&] { ran.fetch_add(1, std::memory_order_relaxed); }));
                        accepted.fetch_add(1, std::memory_order_relaxed);
                    }
                } catch (const std::runtime_error&) {
                }
                for (auto& f : futures) f.get();
            });
        std::this_thread::sleep_for(200us);
        pool.shutdown();
        for (auto& t : submitters) t.join();
        CHECK_EQ(ran.load(), accepted.load());
    }
}

THREAD_TEST("several threads can call shutdown, and each waits for the tasks") {
    for (int round = 0; round < 40; ++round) {
        ThreadPool pool(2);
        std::vector<int> results(50, 0);  // plain ints: shutdown must make them visible
        for (int i = 0; i < 50; ++i) pool.submit([&results, i] { results[i] = i + 1; });
        std::vector<std::thread> callers;
        for (int t = 0; t < 3; ++t)
            callers.emplace_back([&] {
                pool.shutdown();
                for (int i = 0; i < 50; ++i) CHECK_EQ(results[i], i + 1);
            });
        for (auto& t : callers) t.join();
    }
}
