#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <climits>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>

using namespace std::chrono_literals;

// A sink that stores lines. Only the background thread writes to it, and flush() or the destructor must
// make them visible, so it needs no lock.
struct Lines {
    std::vector<std::string> v;
    AsyncLogger::Sink sink() { return [this](std::string_view s) { v.emplace_back(s); }; }
};

// A sink that waits at a gate, so a test can keep the background thread busy for as long as it likes.
struct Gate {
    std::mutex m;
    std::condition_variable cv;
    bool open = false;
    int waiting = 0;
    std::vector<std::string> v;
    AsyncLogger::Sink sink() {
        return [this](std::string_view s) {
            std::unique_lock lock(m);
            ++waiting;
            cv.notify_all();
            cv.wait(lock, [&] { return open; });
            --waiting;
            v.emplace_back(s);
        };
    }
    void wait_until_blocked() {
        std::unique_lock lock(m);
        cv.wait(lock, [&] { return waiting > 0; });
    }
    void set(bool o) {
        std::lock_guard lock(m);
        open = o;
        cv.notify_all();
    }
};

SAMPLE("formats a record on the background thread") {
    Lines out;
    AsyncLogger log({"started", "order {} filled at {}"}, 8, out.sink());
    CHECK(log.log(1000, 0));
    CHECK(log.log(1005, 1, 42, 101.25));
    log.flush();
    CHECK_EQ(out.v.size(), 2);
    CHECK_EQ(out.v[0], "1000 started");
    CHECK_EQ(out.v[1], "1005 order 42 filled at 101.25");
    CHECK_EQ(log.dropped(), 0);
}

SAMPLE("drops new records while the ring is full") {
    Gate out;
    AsyncLogger log({"n={}"}, 4, out.sink());
    CHECK(log.log(0, 0, 0));
    out.wait_until_blocked();  // the sink now holds record 0, which still uses its slot
    for (int i = 1; i < 4; ++i) CHECK(log.log(i, 0, i));
    CHECK(!log.log(4, 0, 4));
    CHECK(!log.log(5, 0, 5));
    CHECK_EQ(log.dropped(), 2);
    out.set(true);
    log.flush();
    CHECK_EQ(out.v, (std::vector<std::string>{"0 n=0", "1 n=1", "2 n=2", "3 n=3"}));
    CHECK(log.log(6, 0, 6));  // there is room again
    log.flush();
    CHECK_EQ(out.v.back(), "6 n=6");
    CHECK_EQ(log.dropped(), 2);
}

SAMPLE("the destructor writes everything that was accepted") {
    Lines out;
    {
        AsyncLogger log({"n={}"}, 1024, out.sink());
        for (int i = 0; i < 1000; ++i) CHECK(log.log(i, 0, i * 2));
    }
    CHECK_EQ(out.v.size(), 1000);
    for (int i = 0; i < 1000; ++i) CHECK_EQ(out.v[i], std::to_string(i) + " n=" + std::to_string(i * 2));
}

TEST("argument types and extreme values") {
    Lines out;
    AsyncLogger log({"{} {} {} {}", "{}", "a{}b{}{}c", "", "{ } {x} }{ {}"}, 16, out.sink());
    log.log(0, 0, INT_MIN, UINT_MAX, LLONG_MIN, ULLONG_MAX);
    log.log(UINT64_MAX, 0, 0.1, -2.5, 1e100, 3.0);
    log.log(1, 0, short{-3}, static_cast<unsigned short>(65535), -1L, 7UL);
    log.log(2, 1, 1.0 / 3.0);
    log.log(3, 2, 1, 2, 3);
    log.log(4, 3);
    log.log(5, 4, 9);
    log.flush();
    CHECK_EQ(out.v.size(), 7);
    CHECK_EQ(out.v[0], "0 -2147483648 4294967295 -9223372036854775808 18446744073709551615");
    CHECK_EQ(out.v[1], "18446744073709551615 0.1 -2.5 1e+100 3");
    CHECK_EQ(out.v[2], "1 -3 65535 -1 7");
    CHECK_EQ(out.v[3], "2 0.3333333333333333");
    CHECK_EQ(out.v[4], "3 a1b23c");
    CHECK_EQ(out.v[5], "4 ");
    CHECK_EQ(out.v[6], "5 { } {x} }{ 9");
}

TEST("the ring is reused many times") {
    Lines out;
    AsyncLogger log({"{} {}"}, 4, out.sink());
    for (int i = 0; i < 2000; ++i) {
        CHECK(log.log(i, 0, i, i * 0.5));
        if (i % 4 == 3) log.flush();
    }
    log.flush();
    CHECK_EQ(out.v.size(), 2000);
    CHECK_EQ(out.v[1999], "1999 1999 999.5");
    CHECK_EQ(log.dropped(), 0);
}

TEST("log never allocates, and never calls the sink itself") {
    Gate out;
    AsyncLogger log({"{} {} {} {}"}, 256, out.sink());
    log.log(0, 0, 1, 2, 3, 4);
    out.wait_until_blocked();  // the background thread is stuck, so any allocation below comes from log()
    const auto before = jh::alloc_count();
    for (int i = 0; i < 300; ++i) log.log(i, 0, i, -1L, 2.5, 7u);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(log.dropped(), 45);
    out.set(true);
}

TEST("flush waits until the sink has returned") {
    std::atomic<int> finished{0};
    AsyncLogger log({"x"}, 8, [&](std::string_view) {
        std::this_thread::sleep_for(20ms);
        finished.fetch_add(1);
    });
    log.flush();  // nothing to do
    for (int i = 1; i <= 3; ++i) {
        log.log(i, 0);
        log.flush();
        CHECK_EQ(finished.load(), i);
    }
}

TEST("flush returns even if other threads keep logging") {
    std::atomic<bool> stop{false};
    AsyncLogger log({"{}"}, 64, [](std::string_view) { std::this_thread::sleep_for(100us); });
    std::thread busy([&] { while (!stop) log.log(1, 0, 1); });
    std::this_thread::sleep_for(20ms);
    for (int i = 0; i < 5; ++i) {
        log.log(2, 0, 2);
        log.flush();  // the ring never becomes empty, so waiting for that would hang
    }
    stop = true;
    busy.join();
}

THREAD_TEST("several threads log at once") {
    constexpr int kThreads = 4, kEach = 4'000;
    std::vector<std::string> lines;
    std::vector<std::vector<int>> accepted(kThreads);
    std::uint64_t refused = 0;
    {
        AsyncLogger log({"t={} i={} i2={}"}, 256, [&](std::string_view s) { lines.emplace_back(s); });
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([&, t] {
                for (int i = 0; i < kEach; ++i) {
                    if (log.log(i, 0, t, i, static_cast<long>(i) * i)) accepted[t].push_back(i);
                    if (i % 64 == 0) std::this_thread::sleep_for(50us);
                }
            });
        for (auto& t : threads) t.join();
        refused = log.dropped();
    }
    // Each thread's accepted records must all be there, intact and in order.
    std::vector<std::vector<int>> written(kThreads);
    for (const auto& line : lines) {
        int ts = -1, t = -1, i = -1;
        long sq = -1;
        CHECK_MSG(std::sscanf(line.c_str(), "%d t=%d i=%d i2=%ld", &ts, &t, &i, &sq) == 4, "malformed line: " + line);
        CHECK_MSG(t >= 0 && t < kThreads && ts == i && sq == static_cast<long>(i) * i, "corrupted line: " + line);
        written[t].push_back(i);
    }
    std::size_t total = 0;
    for (int t = 0; t < kThreads; ++t) {
        CHECK_MSG(written[t] == accepted[t], "thread " + std::to_string(t) + ": the lines written differ from the records accepted");
        total += accepted[t].size();
    }
    CHECK_EQ(total + refused, std::size_t{kThreads} * kEach);
}

THREAD_TEST("flush makes the sink's work visible") {
    std::vector<std::string> lines;  // no lock: flush() alone must make this safe
    AsyncLogger log({"{}"}, 64, [&](std::string_view s) { lines.emplace_back(s); });
    std::size_t expected = 0;
    for (int round = 0; round < 200; ++round) {
        for (int i = 0; i < 10; ++i) {
            CHECK(log.log(round, 0, i));
            ++expected;
        }
        log.flush();
        CHECK_EQ(lines.size(), expected);
        CHECK_EQ(lines.back(), std::to_string(round) + " 9");
    }
}

PERF_TEST("cost of one log call") {
    constexpr int N = 4000;
    Gate out;
    AsyncLogger log({"order {} side {} price {} qty {}"}, 8192, out.sink());
    double ours = 1e300;
    for (int round = 0; round < 20; ++round) {
        // Keep the background thread out of the way, so this measures only the hot path.
        out.set(false);
        log.log(0, 0, 0, 0, 0.0, 0);
        out.wait_until_blocked();
        ours = std::min(ours, jh::best_ns(1, [&] {
            for (int i = 0; i < N; ++i) log.log(i, 0, i, 1, i * 0.01, 100u);
        }));
        out.set(true);
        log.flush();
    }
    CHECK_EQ(log.dropped(), 0);
    char buf[128];
    const double theirs = jh::best_ns(20, [&] {
        for (int i = 0; i < N; ++i) {
            std::snprintf(buf, sizeof buf, "%d order %d side %d price %g qty %u", i, i, 1, i * 0.01, 100u);
            jh::do_not_optimize(buf);
        }
    });
    jh::metric("per log call", ours / N, "ns");
    jh::metric("formatting the same line with snprintf", theirs / N, "ns");
    CHECK_MSG(ours * 3 < theirs, "log() costs more than a third of the time it takes to format the line");
}
