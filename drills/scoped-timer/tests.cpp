#include "solution.hpp"
#include "harness.hpp"
#include <stdexcept>
#include <thread>

template <class Unit>
struct FakeClock {
    using duration = Unit;
    using rep = typename Unit::rep;
    using period = typename Unit::period;
    using time_point = std::chrono::time_point<FakeClock>;
    static constexpr bool is_steady = true;
    static inline rep t = 0;
    static time_point now() { return time_point(duration(t)); }
};
using Nano = FakeClock<std::chrono::nanoseconds>;
using Micro = FakeClock<std::chrono::microseconds>;

SAMPLE("two scopes share one total") {
    std::int64_t total = 0;
    { ScopedTimer<Nano> t(total); Nano::t += 100; }
    CHECK_EQ(total, 100);
    Nano::t += 1000;  // not timed
    { ScopedTimer<Nano> t(total); Nano::t += 50; }
    CHECK_EQ(total, 150);
}

SAMPLE("stop records once") {
    std::int64_t total = 0;
    {
        ScopedTimer<Nano> t(total);
        Nano::t += 10;
        t.stop();
        CHECK_EQ(total, 10);
        Nano::t += 10;
        t.stop();
    }
    CHECK_EQ(total, 10);
}

TEST("an exception still records") {
    std::int64_t total = 0;
    try {
        ScopedTimer<Nano> t(total);
        Nano::t += 30;
        throw std::runtime_error("x");
    } catch (const std::runtime_error&) {}
    CHECK_EQ(total, 30);
}

TEST("a move keeps the start time and records once") {
    std::int64_t total = 0;
    {
        ScopedTimer<Nano> a(total);
        Nano::t += 5;
        {
            ScopedTimer<Nano> b(std::move(a));
            Nano::t += 5;
        }
        CHECK_EQ(total, 10);
        Nano::t += 100;
        a.stop();
    }
    CHECK_EQ(total, 10);
}

TEST("copying and assignment don't compile") {
    using T = ScopedTimer<Nano>;
    CHECK(std::is_move_constructible_v<T>);
    CHECK(!std::is_copy_constructible_v<T>);
    CHECK(!std::is_copy_assignable_v<T>);
    CHECK(!std::is_move_assignable_v<T>);
}

TEST("other units become nanoseconds") {
    std::int64_t total = 0;
    { ScopedTimer<Micro> t(total); Micro::t += 7; }
    CHECK_EQ(total, 7000);
}

TEST("the default clock measures real time") {
    std::int64_t total = 0;
    {
        ScopedTimer t(total);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    CHECK_MSG(total >= 5'000'000, "slept for 5 ms, but recorded " + std::to_string(total) + " ns");
}
