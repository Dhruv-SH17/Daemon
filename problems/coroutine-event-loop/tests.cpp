#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <stdexcept>

using Log = std::vector<std::string>;

static Task<int> quote(EventLoop& loop, int price, int delay) {
    co_await loop.sleep(delay);
    co_return price;
}
static Task<> note_after(EventLoop& loop, Log& log, std::string name, int delay) {
    co_await loop.sleep(delay);
    log.push_back(name + "@" + std::to_string(loop.now()));
}

static Task<> strategy(EventLoop& loop, Log& log) {
    int a = co_await quote(loop, 100, 5);
    int b = co_await quote(loop, 101, 10);
    log.push_back(std::to_string(a + b) + " at " + std::to_string(loop.now()));
}
SAMPLE("the example") {
    EventLoop loop;
    Log log;
    loop.spawn(strategy(loop, log));
    CHECK_EQ(log, Log{});
    CHECK_EQ(loop.now(), 0);
    loop.run();
    CHECK_EQ(log, Log{"201 at 15"});
    CHECK_EQ(loop.now(), 15);
}

SAMPLE("tasks sleep side by side") {
    EventLoop loop;
    Log log;
    loop.spawn(note_after(loop, log, "slow", 30));
    loop.spawn(note_after(loop, log, "fast", 10));
    loop.spawn(note_after(loop, log, "middle", 20));
    loop.run();
    CHECK_EQ(log, (Log{"fast@10", "middle@20", "slow@30"}));
}

TEST("equal times run in the order they were asked for") {
    EventLoop loop;
    Log log, expected;
    for (int i = 0; i < 50; ++i) {
        loop.spawn(note_after(loop, log, std::to_string(i), 7));
        expected.push_back(std::to_string(i) + "@7");
    }
    loop.run();
    CHECK_EQ(log, expected);
}

static Task<> steps(EventLoop& loop, Log& log, std::string name, int n) {
    for (int i = 0; i < n; ++i) {
        log.push_back(name + std::to_string(i));
        co_await loop.sleep(0);
    }
}
TEST("sleep(0) lets the others run") {
    EventLoop loop;
    Log log;
    loop.spawn(steps(loop, log, "a", 3));
    loop.spawn(steps(loop, log, "b", 2));
    loop.run();
    CHECK_EQ(log, (Log{"a0", "b0", "a1", "b1", "a2"}));
    CHECK_EQ(loop.now(), 0);
}

static Task<> spawner(EventLoop& loop, Log& log) {
    co_await loop.sleep(5);
    loop.spawn(note_after(loop, log, "child", 0));
    log.push_back("parent");
    co_await loop.sleep(5);
    log.push_back("parent again");
}
TEST("spawning from a running task") {
    EventLoop loop;
    Log log;
    loop.spawn(spawner(loop, log));
    loop.spawn(note_after(loop, log, "other", 5));
    loop.run();
    CHECK_EQ(log, (Log{"parent", "other@5", "child@5", "parent again"}));
}

struct Price {  // no default constructor, and can only be moved
    explicit Price(int v) : v(std::make_unique<int>(v)) {}
    std::unique_ptr<int> v;
};
static Task<Price> make_price(int v) { co_return Price(v); }
static Task<std::string> make_string() { co_return "a string that is too long for the small buffer"; }
static Task<> read_results(std::string& out) {
    Price p = co_await make_price(42);
    out = std::to_string(*p.v) + " " + co_await make_string();
}
TEST("results are moved out") {
    EventLoop loop;
    std::string out;
    loop.spawn(read_results(out));
    loop.run();
    CHECK_EQ(out, "42 a string that is too long for the small buffer");
}

static Task<int> fails(EventLoop& loop, int delay) {
    if (delay > 0) co_await loop.sleep(delay);
    throw std::runtime_error("link down");
    co_return 0;
}
static Task<int> passes_it_on(EventLoop& loop, int delay) { co_return 1 + co_await fails(loop, delay); }
static Task<> catches(EventLoop& loop, Log& log, int delay) {
    try {
        (void)co_await passes_it_on(loop, delay);
        log.push_back("no error");
    } catch (const std::runtime_error& e) {
        log.push_back(e.what());
    }
    co_await loop.sleep(1);
    log.push_back("carried on");
}
TEST("an exception reaches the task that waits") {
    for (int delay : {0, 3}) {
        EventLoop loop;
        Log log;
        loop.spawn(catches(loop, log, delay));
        loop.run();
        CHECK_EQ(log, (Log{"link down", "carried on"}));
    }
}

static Task<> fails_alone(EventLoop& loop, int delay) { (void)co_await fails(loop, delay); }
TEST("an exception that nobody catches comes out of run") {
    EventLoop loop;
    Log log;
    loop.spawn(note_after(loop, log, "a", 1));
    loop.spawn(fails_alone(loop, 2));
    loop.spawn(note_after(loop, log, "b", 3));
    loop.spawn(fails_alone(loop, 0));
    CHECK_THROWS_AS(loop.run(), std::runtime_error);
    CHECK_EQ(log, Log{});
    CHECK_THROWS_AS(loop.run(), std::runtime_error);
    CHECK_EQ(log, Log{"a@1"});
    loop.run();
    CHECK_EQ(log, (Log{"a@1", "b@3"}));
}

static Task<> flag(bool& ran) {
    ran = true;
    co_return;
}
TEST("a task does nothing until it's awaited") {
    bool ran = false;
    { auto t = flag(ran); auto moved = std::move(t); }
    CHECK_EQ(ran, false);
    EventLoop loop;
    loop.spawn(flag(ran));
    CHECK_EQ(ran, false);
    loop.run();
    CHECK_EQ(ran, true);
}

struct Note {
    std::string& log;
    ~Note() { log += '~'; }
};
static Task<int> inner_wait(EventLoop& loop, std::string& log) {
    Note note{log};
    co_await loop.sleep(1000);
    log += "never";
    co_return 1;
}
static Task<> outer_wait(EventLoop& loop, std::string& log) {
    Note note{log};
    (void)co_await inner_wait(loop, log);
    log += "never";
}
static Task<> stop(EventLoop& loop) {
    co_await loop.sleep(1);
    throw std::runtime_error("stop");
}
TEST("destroying the loop frees unfinished tasks") {
    std::string log;
    {
        EventLoop loop;
        loop.spawn(outer_wait(loop, log));
        loop.spawn(outer_wait(loop, log));
        loop.spawn(stop(loop));
        CHECK_THROWS_AS(loop.run(), std::runtime_error);
        CHECK_EQ(log, "");
        loop.spawn(outer_wait(loop, log));  // never starts
    }
    CHECK_EQ(log, "~~~~");
}

TEST("running again carries on from the same time") {
    EventLoop loop;
    Log log;
    loop.run();
    loop.spawn(note_after(loop, log, "a", 10));
    loop.run();
    loop.spawn(note_after(loop, log, "b", 10));
    loop.run();
    CHECK_EQ(log, (Log{"a@10", "b@20"}));
}

static Task<long> depth(EventLoop& loop, int n) {
    if (n == 0) {
        co_await loop.sleep(1);
        co_return 0;
    }
    co_return 1 + co_await depth(loop, n - 1);
}
static Task<> store(Task<long> t, long& out) { out = co_await std::move(t); }
TEST("tasks inside tasks") {
    EventLoop loop;
    long a = 0, b = 0;
    loop.spawn(store(depth(loop, 100), a));
    loop.spawn(store(depth(loop, 3), b));
    loop.run();
    CHECK_EQ(a, 100);
    CHECK_EQ(b, 3);
}

TEST("random sleeps match a sorted list") {
    std::uint64_t x = 12345;
    for (int round = 0; round < 30; ++round) {
        EventLoop loop;
        Log log;
        std::vector<std::pair<int, int>> order;
        for (int i = 0; i < 40; ++i) {
            x = x * 6364136223846793005ULL + 1442695040888963407ULL;
            const int delay = static_cast<int>((x >> 33) % 15);
            order.push_back({delay, i});
            loop.spawn(note_after(loop, log, std::to_string(i), delay));
        }
        std::sort(order.begin(), order.end());
        Log expected;
        for (auto [delay, i] : order) expected.push_back(std::to_string(i) + "@" + std::to_string(delay));
        loop.run();
        CHECK_EQ(log, expected);
    }
}

[[gnu::noinline]] static Task<long> immediate(long x) { co_return x; }
static Task<> sum(long n, long& out) {
    for (long i = 1; i <= n; ++i) out += co_await immediate(i);
}
PERF_TEST("awaits a million tasks without growing the stack") {
    EventLoop loop;
    long out = 0;
    const long n = 1'000'000;
    const double ns = jh::best_ns(1, [&] {
        loop.spawn(sum(n, out));
        loop.run();
    });
    CHECK_EQ(out, n * (n + 1) / 2);
    jh::metric("each task", ns / n, "ns");
}
