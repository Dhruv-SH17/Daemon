#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <barrier>
#include <chrono>
#include <map>
#include <random>
#include <thread>

SAMPLE("the example") {
    RiskGate gate;
    CHECK(gate.add_account("ACC1", 1000));
    CHECK(gate.try_reserve("ACC1", 1, 600) == Decision::accepted);
    CHECK(gate.try_reserve("ACC1", 2, 500) == Decision::over_limit);
    CHECK(gate.reduce("ACC1", 1, 200));
    CHECK(gate.try_reserve("ACC1", 2, 500) == Decision::accepted);
    CHECK_EQ(gate.used("ACC1"), 900);
    CHECK_EQ(gate.headroom("ACC1"), 100);
    CHECK_EQ(gate.release("ACC1", 1), 400);
}

SAMPLE("halting") {
    RiskGate gate;
    gate.add_account("A", 100);
    CHECK(gate.try_reserve("A", 1, 10) == Decision::accepted);
    gate.halt();
    CHECK(gate.halted());
    CHECK(gate.try_reserve("A", 2, 10) == Decision::halted);
    CHECK(gate.resize("A", 1, 20));
    CHECK_EQ(gate.release("A", 1), 20);
    gate.drain();
    gate.resume();
    CHECK(gate.try_reserve("A", 2, 10) == Decision::accepted);
}

TEST("each reason for a rejection") {
    RiskGate gate;
    CHECK(!gate.add_account("", 5));
    CHECK(!gate.add_account("A", -1));
    CHECK(gate.add_account("A", 100));
    CHECK(!gate.add_account("A", 200));
    CHECK_EQ(gate.limit("A"), 100);
    CHECK(gate.try_reserve("A", 1, 0) == Decision::invalid);
    CHECK(gate.try_reserve("A", 1, -5) == Decision::invalid);
    CHECK(gate.try_reserve("B", 1, 5) == Decision::unknown_account);
    CHECK(gate.try_reserve("A", 1, 100) == Decision::accepted);
    CHECK(gate.try_reserve("A", 1, 1) == Decision::duplicate);
    CHECK(gate.try_reserve("A", 2, 1) == Decision::over_limit);
    CHECK_EQ(gate.stats(), (GateStats{1, 5, 0, 100}));
    CHECK_EQ(gate.journal().latest(), (std::vector<std::string>{"A #1 0 invalid", "A #1 -5 invalid", "B #1 5 unknown account", "A #1 100 accepted",
                                                                "A #1 1 duplicate", "A #2 1 over limit"}));
    CHECK(!gate.wait_until_flat("B"));
}

TEST("changing the limit and the size") {
    RiskGate gate;
    gate.add_account("A", 100);
    gate.try_reserve("A", 1, 60);
    CHECK(gate.set_limit("A", 50));
    CHECK(!gate.set_limit("A", -1));
    CHECK(!gate.set_limit("B", 1));
    CHECK_EQ(gate.headroom("A"), 0);
    CHECK_EQ(gate.headroom("B"), 0);
    CHECK(!gate.resize("A", 1, 61));
    CHECK(gate.resize("A", 1, 55));
    CHECK(gate.resize("A", 1, 30));
    CHECK(gate.resize("A", 1, 50));
    CHECK(!gate.resize("A", 1, 0));
    CHECK(!gate.resize("A", 2, 5));
    CHECK(!gate.reduce("A", 1, 51));
    CHECK(!gate.reduce("A", 1, 0));
    CHECK(gate.reduce("A", 1, 50));
    CHECK(!gate.open_amount("A", 1).has_value());
    CHECK_EQ(gate.stats().closed, 1);
    CHECK_EQ(gate.release("A", 1), 0);
}

TEST("random calls match a simple model") {
    std::mt19937 rng(3);
    RiskGate gate;
    std::map<std::string, std::map<std::uint64_t, std::int64_t>> model;
    for (const char* name : {"A", "B", "C"}) gate.add_account(name, 100), model[name];
    GateStats want;
    const auto used = [&](const std::string& n) {
        std::int64_t total = 0;
        for (const auto& [id, left] : model[n]) total += left;
        return total;
    };
    for (int i = 0; i < 20'000; ++i) {
        const std::string name(1, static_cast<char>('A' + rng() % 3));
        auto& open = model[name];
        const std::uint64_t id = rng() % 8;
        const std::int64_t amount = 1 + static_cast<std::int64_t>(rng() % 50);
        if (rng() % 2) {
            const bool ok = !open.contains(id) && used(name) + amount <= 100;
            CHECK_EQ(gate.try_reserve(name, id, amount) == Decision::accepted, ok);
            if (ok) open[id] = amount, ++want.accepted, want.accepted_amount += amount;
            else ++want.rejected;
        } else if (rng() % 2) {
            const bool ok = open.contains(id) && open[id] >= amount;
            CHECK_EQ(gate.reduce(name, id, amount), ok);
            if (ok && (open[id] -= amount) == 0) open.erase(id), ++want.closed;
        } else {
            CHECK_EQ(gate.release(name, id), open.contains(id) ? open[id] : 0);
            want.closed += open.erase(id);
        }
        CHECK_EQ(gate.used(name), used(name));
        CHECK_EQ(gate.headroom(name), 100 - used(name));
    }
    CHECK_EQ(gate.stats(), want);
    for (const AccountView& view : gate.accounts()) CHECK_EQ(view.orders, model[view.name].size());
    CHECK_EQ(gate.journal().written(), want.accepted + want.rejected);
    CHECK_EQ(gate.journal().latest().size(), 1000);
}

THREAD_TEST("two orders can't share the last of the room") {
    constexpr int kThreads = 4, kRounds = 1500;
    RiskGate gate;
    gate.add_account("A", 100);
    std::barrier sync(kThreads);
    std::atomic<int> accepted{0};
    int worst = 0;
    std::int64_t most = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            for (int r = 0; r < kRounds; ++r) {
                const std::uint64_t id = static_cast<std::uint64_t>(r * kThreads + t);
                sync.arrive_and_wait();
                if (gate.try_reserve("A", id, 60) == Decision::accepted) accepted.fetch_add(1);
                sync.arrive_and_wait();
                if (t == 0) worst = std::max(worst, accepted.exchange(0)), most = std::max(most, gate.used("A"));
                sync.arrive_and_wait();
                gate.release("A", id);
            }
        });
    }
    for (auto& t : threads) t.join();
    CHECK_MSG(most <= 100, "the limit is 100, but " + std::to_string(most) + " was in use, after " + std::to_string(worst) + " orders were accepted at once");
    CHECK_EQ(worst, 1);
}

THREAD_TEST("the same order can't be accepted twice") {
    constexpr int kThreads = 4, kRounds = 1500;
    RiskGate gate;
    gate.add_account("A", 1'000'000);
    std::barrier sync(kThreads);
    std::vector<std::thread> threads;
    std::atomic<int> accepted{0};
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&] {
            for (int r = 0; r < kRounds; ++r) {
                sync.arrive_and_wait();
                if (gate.try_reserve("A", static_cast<std::uint64_t>(r), 1) == Decision::accepted) accepted.fetch_add(1);
            }
        });
    }
    for (auto& t : threads) t.join();
    CHECK_EQ(accepted.load(), kRounds);
    CHECK_EQ(gate.used("A"), kRounds);
}

THREAD_TEST("no order is accepted once halt() has returned") {
    constexpr int kThreads = 3, kRounds = 2000;
    RiskGate gate;
    gate.add_account("A", 1'000'000'000);
    std::barrier sync(kThreads + 1);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            for (int r = 0; r < kRounds; ++r) {
                sync.arrive_and_wait();
                for (int i = 0; i < 4; ++i) gate.try_reserve("A", static_cast<std::uint64_t>((r * kThreads + t) * 4 + i), 1);
                sync.arrive_and_wait();
            }
        });
    }
    int late = 0;
    for (int r = 0; r < kRounds; ++r) {
        sync.arrive_and_wait();
        for (int spin = 0; spin < (r % 50) * 20; ++spin) jh::do_not_optimize(spin);
        gate.halt();
        const std::int64_t before = gate.used("A");
        sync.arrive_and_wait();
        late += gate.used("A") != before;
        gate.resume();
    }
    for (auto& t : threads) t.join();
    CHECK_MSG(late == 0, "orders were accepted after halt() had returned, in " + std::to_string(late) + " of " + std::to_string(kRounds) + " rounds");
}

THREAD_TEST("everyone who waits for an account is woken") {
    using namespace std::chrono_literals;
    constexpr int kWaiters = 3;
    int stuck = 0;
    for (int round = 0; round < 3; ++round) {
        RiskGate gate;
        gate.add_account("A", 100);
        gate.try_reserve("A", 1, 10);
        std::atomic<int> woken{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < kWaiters; ++t) {
            threads.emplace_back([&] {
                gate.wait_until_flat("A");
                woken.fetch_add(1);
            });
        }
        std::this_thread::sleep_for(50ms);
        CHECK_EQ(woken.load(), 0);
        gate.release("A", 1);
        for (int i = 0; i < 200 && woken.load() < kWaiters; ++i) std::this_thread::sleep_for(1ms);
        stuck = std::max(stuck, kWaiters - woken.load());
        // Free any that are stuck, so that the test can end.
        while (woken.load() < kWaiters) {
            gate.try_reserve("A", 2, 10);
            gate.release("A", 2);
            std::this_thread::sleep_for(1ms);
        }
        for (auto& t : threads) t.join();
    }
    CHECK_MSG(stuck == 0, std::to_string(stuck) + " of " + std::to_string(kWaiters) + " threads were still waiting after the last order had closed");
}

THREAD_TEST("counts add up while threads use different accounts") {
    constexpr int kThreads = 4, kOrders = 3000;
    RiskGate gate;
    std::vector<std::thread> threads;
    std::atomic<bool> done{false};
    std::thread reader([&] {
        while (!done.load()) {
            const GateStats s = gate.stats();
            CHECK(s.closed <= s.accepted + kThreads);
            CHECK(gate.accounts().size() <= kThreads);
            std::this_thread::yield();
        }
    });
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            const std::string name(1, static_cast<char>('A' + t));
            gate.add_account(name, 100);
            for (int i = 0; i < kOrders; ++i) {
                const auto id = static_cast<std::uint64_t>(i);
                gate.try_reserve(name, id, 60);
                gate.try_reserve(name, id + kOrders, 60);
                gate.release(name, id);
            }
        });
    }
    for (auto& t : threads) t.join();
    done.store(true);
    reader.join();
    constexpr std::uint64_t kAll = kThreads * kOrders;
    CHECK_EQ(gate.stats(), (GateStats{kAll, kAll, kAll, static_cast<std::int64_t>(kAll) * 60}));
}
