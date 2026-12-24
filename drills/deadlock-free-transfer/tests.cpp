#include "solution.hpp"
#include "harness.hpp"
#include <thread>

SAMPLE("moves money, or refuses") {
    Account a(1, 100), b(2, 0);
    CHECK(transfer(a, b, 30));
    CHECK_EQ(a.balance, 70);
    CHECK_EQ(b.balance, 30);
    CHECK(!transfer(a, b, 80));
    CHECK_EQ(a.balance, 70);
    CHECK_EQ(b.balance, 30);
    CHECK_EQ(combined(a, b), 100);
    CHECK_EQ(combined(b, a), 100);
}

TEST("both directions, and the whole balance") {
    Account a(7, 5), b(3, 0);
    CHECK(transfer(a, b, 5));
    CHECK(!transfer(a, b, 1));
    CHECK(transfer(b, a, 5));
    CHECK_EQ(a.balance, 5);
    CHECK_EQ(b.balance, 0);
}

TEST("a transfer to the same account") {
    Account a(1, 10);
    CHECK(transfer(a, a, 10));
    CHECK(!transfer(a, a, 11));
    CHECK_EQ(a.balance, 10);
}

THREAD_TEST("opposite transfers never deadlock, and no money goes missing") {
    Account a(1, 1000), b(2, 1000);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 10'000; ++i) t % 2 ? transfer(a, b, 1 + i % 9) : transfer(b, a, 1 + i % 9);
        });
    threads.emplace_back([&] {
        for (int i = 0; i < 10'000; ++i) CHECK_MSG(combined(a, b) == 2000, "combined saw money in flight");
    });
    for (auto& t : threads) t.join();
    CHECK_EQ(a.balance + b.balance, 2000);
}

THREAD_TEST("a ring of accounts") {
    Account x(10, 100), y(20, 100), z(30, 100);
    Account* ring[] = {&x, &y, &z};
    std::vector<std::thread> threads;
    for (std::size_t t = 0; t < 3; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 10'000; ++i) transfer(*ring[t], *ring[(t + 1) % 3], 1);
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(x.balance + y.balance + z.balance, 300);
}
