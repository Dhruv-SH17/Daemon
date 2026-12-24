#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <memory>
#include <thread>

SAMPLE("fill, then cancel the rest") {
    LiveOrder o(100);
    CHECK_EQ(o.fill(30), 30);
    CHECK_EQ(o.remaining(), 70);
    CHECK(o.status() == Status::Live);
    CHECK_EQ(o.cancel(), 70);
    CHECK(o.status() == Status::Cancelled);
    CHECK_EQ(o.fill(10), 0);
    CHECK_EQ(o.cancel(), 0);
    CHECK_EQ(o.remaining(), 0);
}

TEST("a filled order can't be cancelled") {
    LiveOrder o(10);
    CHECK_EQ(o.fill(4), 4);
    CHECK_EQ(o.fill(50), 6);
    CHECK(o.status() == Status::Filled);
    CHECK_EQ(o.cancel(), 0);
    CHECK(o.status() == Status::Filled);
    CHECK_EQ(o.fill(1), 0);
}

TEST("the largest quantity") {
    LiveOrder o(2'147'483'647u);
    CHECK_EQ(o.fill(1), 1);
    CHECK_EQ(o.remaining(), 2'147'483'646u);
    CHECK_EQ(o.fill(2'147'483'647u), 2'147'483'646u);
    CHECK(o.status() == Status::Filled);
}

THREAD_TEST("every share is filled or cancelled exactly once") {
    constexpr int kFillers = 3, kRounds = 4'000;
    constexpr std::uint32_t kQty = 60;
    std::vector<std::unique_ptr<LiveOrder>> orders;
    for (int i = 0; i < kRounds; ++i) orders.push_back(std::make_unique<LiveOrder>(kQty));
    std::vector<std::uint32_t> filled[kFillers], cancelled(kRounds);
    std::barrier start(kFillers + 1);
    std::vector<std::thread> threads;
    for (int t = 0; t < kFillers; ++t) {
        filled[t].resize(kRounds);
        threads.emplace_back([&, t] {
            for (std::size_t i = 0; i < kRounds; ++i) {
                start.arrive_and_wait();
                while (const auto got = orders[i]->fill(1 + static_cast<std::uint32_t>(t))) filled[t][i] += got;
            }
        });
    }
    for (std::size_t i = 0; i < kRounds; ++i) {
        start.arrive_and_wait();
        for (int spin = 0; spin < static_cast<int>(i % 64); ++spin) jh::do_not_optimize(spin);
        cancelled[i] = orders[i]->cancel();
    }
    for (auto& t : threads) t.join();
    for (std::size_t i = 0; i < kRounds; ++i) {
        std::uint32_t sum = cancelled[i];
        for (auto& f : filled) sum += f[i];
        CHECK_MSG(sum == kQty, "filled plus cancelled came to " + std::to_string(sum) + ", not 60");
        CHECK(orders[i]->status() == (cancelled[i] ? Status::Cancelled : Status::Filled));
    }
}
