#include "solution.hpp"
#include "harness.hpp"
#include <atomic>
#include <thread>

SAMPLE("reserve and move") {
    Inventory inv;
    inv.add("AAPL", 100);
    CHECK(inv.reserve("AAPL", 70));
    CHECK(!inv.reserve("AAPL", 70));
    CHECK_EQ(inv.available("AAPL"), 30);
    CHECK(inv.move("AAPL", "MSFT", 10));
    CHECK_EQ(inv.available("MSFT"), 10);
    CHECK_EQ(inv.available("AAPL"), 20);
}

TEST("unknown symbols, exact amounts and moving to the same symbol") {
    Inventory inv;
    CHECK(!inv.reserve("X", 1));
    CHECK(!inv.move("X", "Y", 1));
    CHECK_EQ(inv.available("Y"), 0);
    inv.add("X", 5);
    CHECK(inv.move("X", "X", 5));
    CHECK(!inv.move("X", "X", 6));
    CHECK_EQ(inv.available("X"), 5);
    CHECK(inv.reserve("X", 5));
    CHECK_EQ(inv.available("X"), 0);
    CHECK_EQ(inv.total(), 0);
}

THREAD_TEST("the last share is never sold twice") {
    Inventory inv;
    inv.add("A", 1);
    std::atomic<int> holders{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 20'000; ++i) {
                if (!inv.reserve("A", 1)) continue;
                CHECK_MSG(holders.fetch_add(1) == 0, "two threads reserved the same share");
                holders.fetch_sub(1);
                inv.add("A", 1);
            }
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(inv.available("A"), 1);
}

THREAD_TEST("the total never changes during a move") {
    Inventory inv;
    inv.add("A", 10);
    inv.add("B", 10);
    std::atomic<bool> done{false};
    std::thread reader([&] {
        while (!done.load(std::memory_order_relaxed)) CHECK_EQ(inv.total(), 20);
    });
    std::vector<std::thread> movers;
    for (int t = 0; t < 2; ++t)
        movers.emplace_back([&, t] {
            for (int i = 0; i < 20'000; ++i) inv.move(t ? "A" : "B", t ? "B" : "A", 1 + i % 3);
        });
    for (auto& t : movers) t.join();
    done.store(true, std::memory_order_relaxed);
    reader.join();
    CHECK_EQ(inv.total(), 20);
}
