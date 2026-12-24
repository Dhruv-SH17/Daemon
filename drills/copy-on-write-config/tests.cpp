#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <stdexcept>
#include <thread>
using namespace std::chrono_literals;

SAMPLE("a reader keeps its version") {
    Versioned<std::map<std::string, int>> limits({{"AAPL", 100}});
    auto before = limits.read();
    limits.update([](auto& m) { m["AAPL"] = 200; });
    CHECK_EQ(before->at("AAPL"), 100);
    CHECK_EQ(limits.read()->at("AAPL"), 200);
}

TEST("an update that throws changes nothing") {
    Versioned<std::vector<int>> v({1, 2});
    auto before = v.read();
    CHECK_THROWS_AS(v.update([](auto& x) { x.push_back(3); throw std::runtime_error("bad limit"); }), std::runtime_error);
    CHECK_EQ(*v.read(), (std::vector<int>{1, 2}));
    v.update([](auto& x) { x.push_back(4); });
    CHECK_EQ(*v.read(), (std::vector<int>{1, 2, 4}));
    CHECK_EQ(*before, (std::vector<int>{1, 2}));
}

TEST("reading doesn't wait for an update, and sees the old version") {
    Versioned<int> v(1);
    v.update([&](int& x) {
        x = 2;
        CHECK_EQ(*v.read(), 1);  // hangs if update holds the readers' lock
    });
    CHECK_EQ(*v.read(), 2);
}

struct Counted {
    Counted() { ++alive; }
    Counted(const Counted&) { ++alive; }
    ~Counted() { --alive; }
    static inline std::atomic<int> alive{0};
};

TEST("old versions are freed as soon as nobody holds them") {
    Versioned<Counted> v{Counted{}};
    auto held = v.read();
    for (int i = 0; i < 10; ++i) v.update([](Counted&) {});
    CHECK_EQ(Counted::alive.load(), 2);
    held.reset();
    CHECK_EQ(Counted::alive.load(), 1);
}

THREAD_TEST("no update is lost, and every version is complete") {
    constexpr int kWriters = 3, kEach = 3'000;
    Versioned<std::pair<int, int>> v({0, 0});
    std::atomic<bool> done{false};
    std::thread reader([&] {
        int last = 0;
        while (!done.load(std::memory_order_relaxed)) {
            auto p = v.read();
            CHECK_MSG(p->first == p->second, "a reader saw a half-finished update");
            CHECK_MSG(p->first >= last, "the version went backwards");
            last = p->first;
        }
    });
    std::vector<std::thread> writers;
    for (int t = 0; t < kWriters; ++t)
        writers.emplace_back([&] {
            for (int i = 0; i < kEach; ++i) v.update([](auto& p) { ++p.first; ++p.second; });
        });
    for (auto& w : writers) w.join();
    done.store(true, std::memory_order_relaxed);
    reader.join();
    CHECK_EQ(v.read()->first, kWriters * kEach);
}
