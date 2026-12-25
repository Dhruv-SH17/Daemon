#include "solution.hpp"
#include "harness.hpp"
#include <random>

struct FakeClock : Clock {
    Time t{0};
    mutable int reads = 0;
    Time now() const override { ++reads; return t; }
};
struct FakeLink : Link {
    std::string log;
    void send_heartbeat() override { log += 'H'; }
    void send_test_request() override { log += 'T'; }
    void disconnect() override { log += 'D'; }
};
struct Rig {
    FakeClock clock;
    FakeLink link;
    SessionMonitor monitor;
    explicit Rig(int interval = 1000, int start = 0) : clock{at(start)}, monitor(clock, link, Time(interval)) {}
    static FakeClock at(int ms) { FakeClock c; c.t = Time(ms); return c; }

    // Moves to `ms`, polls, and returns what the monitor did: H, T, D or nothing.
    std::string poll(int ms) {
        clock.t = Time(ms);
        link.log.clear();
        monitor.poll();
        return link.log;
    }
    long long deadline() const {
        const auto d = monitor.next_deadline();
        return d ? d->count() : -1;
    }
    void sent(int ms) { clock.t = Time(ms); monitor.on_sent(); }
    void received(int ms) { clock.t = Time(ms); monitor.on_received(); }
};
const std::string none, H = "H", T = "T", D = "D";

SAMPLE("the example") {
    Rig r;
    CHECK_EQ(r.deadline(), 1000);
    CHECK_EQ(r.poll(999), none);
    CHECK_EQ(r.deadline(), 1000);
    CHECK_EQ(r.poll(1000), H);
    CHECK_EQ(r.deadline(), 1200);
    CHECK_EQ(r.poll(1200), T);
    CHECK_EQ(r.deadline(), 2200);
    CHECK_EQ(r.poll(2200), H);
    CHECK_EQ(r.deadline(), 2400);
    CHECK(r.monitor.connected());
    CHECK_EQ(r.poll(2400), D);
    CHECK(!r.monitor.connected());
    CHECK_EQ(r.deadline(), -1);
}

SAMPLE("messages both ways keep it quiet") {
    Rig r;
    for (int t = 500; t <= 20'000; t += 500) {
        r.sent(t);
        r.received(t);
        CHECK_EQ(r.poll(t + 499), none);
        CHECK_EQ(r.deadline(), t + 1000);
    }
}

TEST("the clock doesn't have to start at 0") {
    Rig r(1000, 50'000);
    CHECK_EQ(r.deadline(), 51'000);
    CHECK_EQ(r.poll(50'999), none);
    CHECK_EQ(r.poll(51'000), H);
}

TEST("sending puts off a heartbeat, but not a test request") {
    Rig r;
    r.sent(900);
    CHECK_EQ(r.deadline(), 1200);
    CHECK_EQ(r.poll(1199), none);
    CHECK_EQ(r.poll(1200), T);
}

TEST("receiving puts off a test request, but not a heartbeat") {
    Rig r;
    r.received(900);
    CHECK_EQ(r.deadline(), 1000);
    CHECK_EQ(r.poll(1000), H);
    CHECK_EQ(r.poll(2000), H);
    CHECK_EQ(r.poll(2099), none);
    CHECK_EQ(r.poll(2100), T);
}

TEST("anything received answers a test request") {
    Rig r;
    CHECK_EQ(r.poll(1200), T);
    r.received(2399);
    CHECK_EQ(r.poll(2400), H);
    CHECK_EQ(r.poll(3400), H);
    CHECK(r.monitor.connected());
}

TEST("after an answer, silence starts a new test request") {
    Rig r;
    CHECK_EQ(r.poll(1200), T);
    r.received(1300);
    CHECK_EQ(r.deadline(), 2200);
    CHECK_EQ(r.poll(2200), H);
    CHECK_EQ(r.deadline(), 2500);
    CHECK_EQ(r.poll(2500), T);
    CHECK_EQ(r.poll(3699), H);
    CHECK_EQ(r.poll(3700), D);
}

TEST("only one test request at a time") {
    Rig r;
    CHECK_EQ(r.poll(1200), T);
    for (int t = 1201; t < 2200; t += 7) CHECK_EQ(r.poll(t), none);
}

TEST("sending doesn't answer a test request") {
    Rig r;
    CHECK_EQ(r.poll(1200), T);
    r.sent(2000);
    CHECK_EQ(r.deadline(), 2400);
    CHECK_EQ(r.poll(2400), D);
}

TEST("a very late poll still gives the other side a chance") {
    Rig r;
    CHECK_EQ(r.poll(3'600'000), T);
    CHECK_EQ(r.deadline(), 3'601'000);
    CHECK_EQ(r.poll(3'600'001), none);
    r.received(3'600'002);
    CHECK_EQ(r.poll(3'600'003), none);
    CHECK(r.monitor.connected());
}

TEST("a deadline can be in the past") {
    Rig r;
    r.clock.t = Time(9000);
    CHECK_EQ(r.deadline(), 1000);
    r.received(9000);
    CHECK_EQ(r.deadline(), 1000);
}

TEST("nothing happens after disconnecting") {
    Rig r;
    CHECK_EQ(r.poll(1200), T);
    CHECK_EQ(r.poll(2400), D);
    r.received(2401);
    r.sent(2402);
    CHECK_EQ(r.poll(2403), none);
    CHECK_EQ(r.poll(99'999), none);
    CHECK(!r.monitor.connected());
    CHECK_EQ(r.deadline(), -1);
}

TEST("each call reads the clock once at most") {
    Rig r;
    CHECK(r.clock.reads <= 1);
    for (int t : {500, 1000, 1200, 2200, 2400}) {
        r.clock.reads = 0;
        r.poll(t);
        CHECK_EQ(r.clock.reads, 1);
    }
    Rig s;
    s.clock.reads = 0;
    s.sent(1);
    CHECK(s.clock.reads <= 1);
    s.clock.reads = 0;
    s.received(2);
    CHECK(s.clock.reads <= 1);
}

TEST("an interval that doesn't divide by 5") {
    Rig r(1234);
    CHECK_EQ(r.poll(1234), H);
    CHECK_EQ(r.deadline(), 1480);
}

TEST("polling only at the deadline misses nothing") {
    std::mt19937 rng(5);
    for (int round = 0; round < 300; ++round) {
        Rig every(50), jumps(50);
        std::string a, b;
        for (int t = 1; t <= 1500; ++t) {
            const unsigned dice = rng() % 60;
            for (Rig* r : {&every, &jumps}) {
                if (dice == 0) r->received(t);
                if (dice == 1) r->sent(t);
            }
            const std::string x = every.poll(t);
            if (!x.empty()) a += x + std::to_string(t) + " ";
            if (jumps.deadline() == t) {
                const std::string y = jumps.poll(t);
                CHECK_MSG(!y.empty(), "poll did nothing at next_deadline");
                b += y + std::to_string(t) + " ";
            }
        }
        CHECK_EQ(b, a);
    }
}
