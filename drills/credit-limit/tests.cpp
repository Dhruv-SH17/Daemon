#include "solution.hpp"
#include "harness.hpp"
#include <thread>

SAMPLE("reserve and release") {
    CreditLimit credit(1000);
    CHECK(credit.try_reserve(700));
    CHECK(!credit.try_reserve(400));
    CHECK_EQ(credit.available(), 300);
    CHECK(credit.try_reserve(300));
    CHECK_EQ(credit.available(), 0);
    credit.release(700);
    CHECK_EQ(credit.available(), 700);
}

TEST("nothing available") {
    CreditLimit credit(0);
    CHECK(!credit.try_reserve(1));
    CHECK_EQ(credit.available(), 0);
}

THREAD_TEST("the limit is never exceeded") {
    CreditLimit credit(10);
    std::atomic<std::int64_t> used{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            const int amount = 3 + t;
            for (int i = 0; i < 20'000; ++i) {
                if (!credit.try_reserve(amount)) continue;
                CHECK_MSG(used.fetch_add(amount) + amount <= 10, "more was reserved than the limit allows");
                used.fetch_sub(amount);
                credit.release(amount);
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(credit.available(), 10);
}

THREAD_TEST("a refused request doesn't disturb anyone else") {
    CreditLimit credit(5);
    std::atomic<bool> done{false};
    std::vector<std::thread> greedy;
    for (int t = 0; t < 2; ++t)
        greedy.emplace_back([&] {
            while (!done.load(std::memory_order_relaxed)) CHECK(!credit.try_reserve(100));
        });
    for (int i = 0; i < 100'000; ++i) {
        CHECK_MSG(credit.available() >= 0, "available() went negative");
        CHECK_MSG(credit.try_reserve(5), "a request that fits was refused");
        credit.release(5);
    }
    done.store(true, std::memory_order_relaxed);
    for (auto& t : greedy) t.join();
}
