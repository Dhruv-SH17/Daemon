#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

struct Detached {
    struct promise_type {
        Detached get_return_object() { return {}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };
};

static Detached wait_for(Event& e, std::vector<int>& log, int id) {
    co_await e;
    log.push_back(id);
}
static Detached wait_for_both(Event& a, Event& b, std::vector<int>& log, int id) {
    co_await a;
    log.push_back(id);
    co_await b;
    log.push_back(id + 1);
}
using Log = std::vector<int>;

SAMPLE("waits until it's set") {
    Event e;
    Log log;
    wait_for(e, log, 1);
    CHECK_EQ(log, Log{});
    CHECK_EQ(e.is_set(), false);
    e.set();
    CHECK_EQ(log, Log{1});
    CHECK_EQ(e.is_set(), true);
}

SAMPLE("resumes in the order they started waiting") {
    Event e;
    Log log;
    for (int i = 1; i <= 5; ++i) wait_for(e, log, i);
    e.set();
    CHECK_EQ(log, (Log{1, 2, 3, 4, 5}));
}

TEST("already set") {
    Event e;
    Log log;
    e.set();
    wait_for(e, log, 7);
    CHECK_EQ(log, Log{7});
}

TEST("setting it again does nothing") {
    Event e;
    Log log;
    wait_for(e, log, 1);
    e.set();
    e.set();
    CHECK_EQ(log, Log{1});
}

TEST("waiting for the same event twice") {
    Event e;
    Log log;
    wait_for_both(e, e, log, 1);
    wait_for(e, log, 9);
    e.set();
    CHECK_EQ(log, (Log{1, 2, 9}));
}

TEST("one event after another") {
    Event a, b;
    Log log;
    wait_for_both(a, b, log, 1);
    wait_for_both(a, b, log, 11);
    b.set();
    CHECK_EQ(log, Log{});
    a.set();
    CHECK_EQ(log, (Log{1, 2, 11, 12}));
}

static Detached starts_another(Event& e, Log& log) {
    co_await e;
    log.push_back(1);
    wait_for(e, log, 2);  // the event counts as set already
    log.push_back(3);
}
TEST("a resumed coroutine starts another waiter") {
    Event e;
    Log log;
    starts_another(e, log);
    wait_for(e, log, 4);
    e.set();
    CHECK_EQ(log, (Log{1, 2, 3, 4}));
}

static Detached count(Event& e, int& n) {
    co_await e;
    ++n;
}
TEST("set doesn't allocate, and waiting allocates only the coroutine's own frame") {
    Event e;
    int n = 0;
    const auto start = jh::alloc_count();
    for (int i = 0; i < 100; ++i) count(e, n);
    const auto waiting = jh::alloc_count();
    e.set();
    const auto after = jh::alloc_count();
    CHECK_EQ(waiting - start, 100u);
    CHECK_EQ(after - waiting, 0u);
    CHECK_EQ(n, 100);
}

TEST("can't be copied") { CHECK(!std::is_copy_constructible_v<Event>); }
