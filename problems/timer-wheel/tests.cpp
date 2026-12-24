#include "solution.hpp"
#include "harness.hpp"
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <utility>
#include <vector>

using Ints = std::vector<int>;
using Times = std::vector<std::uint64_t>;

SAMPLE("timers fire at their deadline, in deadline order") {
    TimerWheel w;
    Ints fired;
    w.schedule(300, [&] { fired.push_back(300); });
    w.schedule(5, [&] { fired.push_back(5); });
    w.schedule(100, [&] { fired.push_back(100); });
    CHECK_EQ(w.size(), 3);
    CHECK_EQ(w.advance(4), 0);
    CHECK_EQ(w.advance(5), 1);
    CHECK_EQ(fired, (Ints{5}));
    CHECK_EQ(w.advance(1000), 2);
    CHECK_EQ(fired, (Ints{5, 100, 300}));
    CHECK_EQ(w.now(), 1000);
    CHECK_EQ(w.size(), 0);
}

SAMPLE("equal deadlines fire in the order they were scheduled") {
    TimerWheel w;
    Ints fired;
    w.schedule(100, [&] { fired.push_back(1); });
    w.advance(90);
    w.schedule(10, [&] { fired.push_back(2); });  // also due at 100
    w.advance(100);
    CHECK_EQ(fired, (Ints{1, 2}));
}

SAMPLE("a cancelled timer never fires") {
    TimerWheel w;
    int fired = 0;
    const auto id = w.schedule(10, [&] { ++fired; });
    CHECK(w.cancel(id));
    CHECK(!w.cancel(id));
    CHECK_EQ(w.size(), 0);
    CHECK_EQ(w.advance(100), 0);
    CHECK_EQ(fired, 0);
}

SAMPLE("a callback can schedule another timer") {
    TimerWheel w;
    Times at;
    std::function<void()> heartbeat = [&] {
        at.push_back(w.now());
        w.schedule(30, heartbeat);
    };
    w.schedule(30, heartbeat);
    CHECK_EQ(w.advance(100), 3);
    CHECK_EQ(at, (Times{30, 60, 90}));
    CHECK_EQ(w.size(), 1);
}

TEST("every delay near a power of two is exact") {
    for (const std::uint64_t start : {0ull, 63ull, 4095ull, 1'000'003ull}) {
        for (int bit = 0; bit < 40; ++bit) {
            for (int off = -1; off <= 1; ++off) {
                const std::uint64_t delay = (std::uint64_t{1} << bit) + static_cast<std::uint64_t>(off);
                if (delay == 0) continue;
                TimerWheel w(start);
                std::uint64_t at = 0;
                w.schedule(delay, [&] { at = w.now(); });
                CHECK_EQ(w.advance(start + delay - 1), 0);
                CHECK_EQ(w.advance(start + delay), 1);
                CHECK_EQ(at, start + delay);
            }
        }
    }
}

TEST("a delay of 0 counts as 1") {
    TimerWheel w(50);
    int fired = 0;
    w.schedule(0, [&] {
        ++fired;
        w.schedule(0, [&] { ++fired; });
    });
    CHECK_EQ(w.advance(50), 0);
    CHECK_EQ(w.advance(51), 1);
    CHECK_EQ(w.advance(51), 0);
    CHECK_EQ(w.advance(52), 1);
    CHECK_EQ(fired, 2);
}

TEST("advancing to the past does nothing") {
    TimerWheel w(100);
    int fired = 0;
    w.schedule(10, [&] { ++fired; });
    CHECK_EQ(w.advance(5), 0);
    CHECK_EQ(w.now(), 100);
    CHECK_EQ(w.advance(110), 1);
    CHECK_EQ(fired, 1);
}

TEST("equal deadlines keep their order at any distance") {
    // Each group is scheduled closer to the same deadline, so the groups start on different levels.
    constexpr std::uint64_t deadline = 5'000'000;
    TimerWheel w;
    Ints fired, want;
    int n = 0;
    for (const std::uint64_t t : {0, 1'000'000, 4'700'000, 4'990'000, 4'999'000, 4'999'900, 4'999'999}) {
        w.advance(t);
        for (int i = 0; i < 3; ++i, ++n) {
            w.schedule(deadline - t, [&fired, n] { fired.push_back(n); });
            want.push_back(n);
        }
    }
    CHECK_EQ(w.advance(deadline - 1), 0);
    CHECK_EQ(w.advance(deadline), n);
    CHECK_EQ(fired, want);
}

TEST("long idle gaps are skipped") {
    constexpr std::uint64_t year = 365ull * 24 * 3600 * 1'000'000'000;  // in nanoseconds
    TimerWheel w;
    Times at;
    w.schedule(year, [&] {
        at.push_back(w.now());
        w.schedule(year, [&] { at.push_back(w.now()); });
    });
    CHECK_EQ(w.advance(10 * year), 2);
    CHECK_EQ(at, (Times{year, 2 * year}));
    CHECK_EQ(w.now(), 10 * year);
    w.schedule(7, [&] { at.push_back(w.now()); });
    CHECK_EQ(w.advance(20 * year), 1);
    CHECK_EQ(at.back(), 10 * year + 7);
}

TEST("deadlines up to the largest 64-bit value") {
    constexpr std::uint64_t top = ~std::uint64_t{0};
    TimerWheel w;
    int fired = 0;
    w.schedule(top, [&] { ++fired; });
    CHECK_EQ(w.advance(top - 1), 0);
    w.schedule(1, [&] { ++fired; });
    CHECK_EQ(w.advance(top), 2);
    CHECK_EQ(fired, 2);
}

TEST("a callback can cancel a timer due at the same tick") {
    TimerWheel w;
    Ints fired;
    TimerWheel::TimerId second = 0, third = 0;
    bool cancelled = false, again = true;
    w.schedule(80, [&] {
        fired.push_back(1);
        cancelled = w.cancel(second);
        again = w.cancel(second);
    });
    second = w.schedule(80, [&] { fired.push_back(2); });
    third = w.schedule(80, [&] { fired.push_back(3); });
    CHECK_EQ(w.advance(80), 2);
    CHECK_EQ(fired, (Ints{1, 3}));
    CHECK(cancelled);
    CHECK(!again);
    CHECK(!w.cancel(third));
}

TEST("inside its own callback a timer is no longer pending") {
    TimerWheel w;
    TimerWheel::TimerId id = 0;
    bool cancelled = true;
    std::size_t size = 99;
    id = w.schedule(3, [&] {
        size = w.size();
        w.schedule(5, [] {});  // may reuse the finished timer's storage
        cancelled = w.cancel(id);
    });
    CHECK_EQ(w.advance(3), 1);
    CHECK_EQ(size, 0);
    CHECK(!cancelled);
    CHECK_EQ(w.size(), 1);
}

TEST("ids are never reused") {
    TimerWheel w;
    std::vector<TimerWheel::TimerId> old;
    int fired = 0;
    for (int i = 0; i < 1000; ++i) {
        const auto id = w.schedule(10, [&] { ++fired; });
        for (std::size_t j = old.size() > 5 ? old.size() - 5 : 0; j < old.size(); ++j) {
            CHECK_MSG(old[j] != id, "schedule returned the id of an earlier timer");
            CHECK_MSG(!w.cancel(old[j]), "cancel accepted the id of a finished timer");
        }
        if (i % 2) CHECK(w.cancel(id));
        else CHECK_EQ(w.advance(w.now() + 10), 1);
        old.push_back(id);
    }
    CHECK_EQ(fired, 500);
}

TEST("callbacks are destroyed once they have fired or been cancelled") {
    auto p = std::make_shared<int>(0);
    {
        TimerWheel w;
        const auto a = w.schedule(1000, [p] {});
        w.schedule(2000, [p] {});
        w.schedule(3000, [p] {});
        CHECK_EQ(p.use_count(), 4);
        w.cancel(a);
        CHECK_EQ(p.use_count(), 3);
        w.advance(2000);
        CHECK_EQ(p.use_count(), 2);
    }
    CHECK_EQ(p.use_count(), 1);
}

TEST("a callback can schedule many timers") {
    TimerWheel w;
    int fired = 0;
    w.schedule(10, [&, ones = std::vector<int>(100, 1)] {
        for (int i = 0; i < 1000; ++i) w.schedule(static_cast<std::uint64_t>(i % 200), [&] { ++fired; });
        fired += ones[99];  // the running callback must still be alive
    });
    CHECK_EQ(w.advance(1000), 1001);
    CHECK_EQ(fired, 1001);
}

TEST("random operations match an ordered map") {
    std::mt19937_64 rng(39);
    auto random_delay = [&] { return rng() >> (rng() % 24 + 40); };  // spread over many magnitudes
    for (int round = 0; round < 6; ++round) {
        const std::uint64_t start = rng() >> (8 * round + 2);
        TimerWheel w(start);
        // The key is (deadline, sequence number), which is exactly the required firing order.
        std::map<std::pair<std::uint64_t, int>, TimerWheel::TimerId> model;
        std::vector<std::pair<std::uint64_t, int>> keys;
        int seq = 0;
        std::uint64_t target = start;
        std::size_t fired_in_step = 0;

        std::function<void()> add = [&] {
            const std::uint64_t delay = random_delay() + 1;
            const std::pair<std::uint64_t, int> key{w.now() + delay, seq++};
            keys.push_back(key);
            model[key] = w.schedule(delay, [&, key] {
                CHECK_MSG(!model.empty(), "a timer fired twice, or after it was cancelled");
                CHECK_EQ(key.first, model.begin()->first.first);
                CHECK_EQ(key.second, model.begin()->first.second);
                CHECK_EQ(w.now(), key.first);
                CHECK(w.now() <= target);
                model.erase(model.begin());
                ++fired_in_step;
                if (rng() % 3 == 0) add();
                if (rng() % 4 == 0 && !model.empty()) {
                    const auto it = rng() % 2 ? model.begin() : std::prev(model.end());
                    CHECK(w.cancel(it->second));
                    model.erase(it);
                }
            });
        };

        for (int step = 0; step < 4000; ++step) {
            const auto op = rng() % 10;
            if (op < 6) add();
            else if (op < 8 && !keys.empty()) {
                const auto it = model.find(keys[rng() % keys.size()]);
                if (it != model.end()) {
                    CHECK(w.cancel(it->second));
                    model.erase(it);
                }
            } else {
                target = w.now() + random_delay();
                fired_in_step = 0;
                const std::size_t n = w.advance(target);
                CHECK_EQ(n, fired_in_step);
                CHECK_EQ(w.now(), target);
                CHECK_MSG(model.empty() || model.begin()->first.first > target, "a timer that was due didn't fire");
            }
            CHECK_EQ(w.size(), model.size());
        }
    }
}

TEST("schedule and cancel stay fast with 100,000 timers in one slot") {
    constexpr int n = 100'000;
    TimerWheel w;
    std::vector<TimerWheel::TimerId> ids;
    int fired = 0;
    for (int i = 0; i < n; ++i) ids.push_back(w.schedule(1000, [&] { ++fired; }));
    for (int i = 0; i < n / 2; ++i) CHECK(w.cancel(ids[static_cast<std::size_t>((i * 7919LL + n / 4) % n)]));
    CHECK_EQ(w.size(), n / 2);
    CHECK_EQ(w.advance(1000), n / 2);
    CHECK_EQ(fired, n / 2);
}
