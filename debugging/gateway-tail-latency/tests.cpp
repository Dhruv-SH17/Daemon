#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstring>
#include <deque>
#include <random>

namespace {

// Moves on by `step` each time it's read.
struct FakeClock : Clock {
    std::uint64_t time = 1000, step = 0;
    std::uint64_t now() override { return time += step; }
};

// Keeps the last message without allocating. Each message takes `cost`, and message number `slow_at` takes `slow_cost`.
struct FakeTransport : Transport {
    explicit FakeTransport(FakeClock& c) : clock(c) {}
    void write(std::string_view message) override {
        size = message.copy(text, sizeof text);
        ++messages;
        clock.time += messages == slow_at ? slow_cost : cost;
    }
    std::string last() const { return {text, size}; }

    FakeClock& clock;
    char text[512];
    std::size_t size = 0, messages = 0, slow_at = 0;
    std::uint64_t cost = 0, slow_cost = 0;
};

struct FakeSink : LogSink {
    void write(std::string_view t) override {
        ++writes;
        text += t;
    }
    std::string text;
    int writes = 0;
};

struct Rig {
    explicit Rig(std::size_t per_second = 1'000'000) : transport(clock), gateway(clock, transport, sink, per_second) {
        gateway.add_instrument("ESZ6", 100, 25);
        gateway.add_instrument("SPXW  261218C05000000", 50, 5);
    }
    FakeClock clock;
    FakeTransport transport;
    FakeSink sink;
    Gateway gateway;
};

std::vector<RecordedOrder> every(std::uint64_t gap, int count) {
    std::vector<RecordedOrder> orders;
    for (int i = 0; i < count; ++i) orders.push_back({static_cast<std::uint64_t>(i) * gap, "ESZ6", Side::buy, 1, 100});
    return orders;
}

}  // namespace

SAMPLE("the example") {
    Rig r;
    const SendResult a = r.gateway.send("ESZ6", Side::buy, 5, 500'025);
    CHECK(a.status == SendStatus::sent);
    CHECK_EQ(r.transport.last(), "35=D|11=" + std::to_string(a.id) + "|55=ESZ6|54=1|38=5|44=500025");
    CHECK(r.gateway.cancel(a.id));
    CHECK_EQ(r.transport.last(), "35=F|41=" + std::to_string(a.id));
    CHECK_EQ(r.sink.writes, 0);
    r.gateway.on_idle();
    const std::string id = std::to_string(a.id);
    CHECK_EQ(r.sink.text, "1000 new " + id + " ESZ6 buy 5 at 500025: sent\n1000 cancel " + id + "\n");
}

SAMPLE("the log waits for a quiet moment") {
    Rig r;
    for (int i = 0; i < 1000; ++i) r.gateway.on_closed(r.gateway.send("ESZ6", Side::sell, 1, 100).id);
    CHECK_EQ(r.sink.writes, 0);
    r.gateway.on_idle();
    CHECK_EQ(std::count(r.sink.text.begin(), r.sink.text.end(), '\n'), 1000);
    const int writes = r.sink.writes;
    r.gateway.on_idle();
    CHECK_EQ(r.sink.writes, writes);
}

SAMPLE("a stall is part of the latency of every order that waited") {
    Rig r;
    r.clock.step = 25;
    r.transport.cost = 500;
    r.transport.slow_at = 1000;
    r.transport.slow_cost = 20'000'000;
    const LatencyReport report = run_load_test(r.gateway, r.clock, every(10'000, 10'000));
    CHECK_EQ(report.orders, 10'000);
    CHECK_MSG(report.p50 >= 500 && report.p50 < 700, "the p50 should be about 500 ns, not " + std::to_string(report.p50));
    // The 2,000 orders that were due during the stall had to wait for it, so it's far more than 1% of them.
    CHECK_MSG(report.p99 > 18'000'000 && report.p99 < 20'700'000, "the p99 should be about 19 ms, not " + std::to_string(report.p99) + " ns");
    CHECK_MSG(report.max >= 20'000'000 && report.max < 20'001'000, "the max should be about 20 ms, not " + std::to_string(report.max) + " ns");
}

TEST("one slow order is reported") {
    Rig r;
    r.clock.step = 100;
    r.transport.cost = 300;
    r.transport.slow_at = 50;
    r.transport.slow_cost = 3'000'000;
    const LatencyReport report = run_load_test(r.gateway, r.clock, every(5'000'000, 100));
    CHECK_EQ(report.orders, 100);
    CHECK(report.p99 < 1000);
    CHECK(report.p999 >= 3'000'000 && report.p999 < 3'001'000);
    CHECK_EQ(report.p999, report.max);
}

TEST("sending and cancelling never allocate") {
    Rig r(1500);
    r.sink.text.reserve(1 << 20);
    const auto step = [&](int i) {
        r.clock.time += 500'000;
        const SendResult a = r.gateway.send(i % 2 ? "ESZ6" : "SPXW  261218C05000000", Side::sell, 50, 1'000'000'000'000'000'000);
        const SendResult b = r.gateway.send("a symbol that isn't known, and is rather long", Side::buy, 1, 1);
        const SendResult c = r.gateway.send("ESZ6", Side::buy, 101, 25);
        r.gateway.cancel(a.id);
        r.gateway.on_closed(a.id);
        return a.id != 0 && b.id == 0 && c.id == 0;
    };
    for (int i = 0; i < 200; ++i) step(i);
    r.gateway.on_idle();
    int with = 0, sent = 0;
    std::size_t most = 0;
    for (int i = 0; i < 3000; ++i) {
        const std::size_t before = jh::alloc_count();
        sent += step(i);
        const std::size_t used = jh::alloc_count() - before;
        with += used > 0;
        most = std::max(most, used);
        if (i % 100 == 99) r.gateway.on_idle();
    }
    CHECK(sent > 1000);
    CHECK_MSG(with == 0, std::to_string(with) + " of 3000 rounds of three orders and a cancel allocated memory, up to " + std::to_string(most) + " times");
}

TEST("reasons for a rejection") {
    Rig r(3);
    CHECK(!r.gateway.add_instrument("ESZ6", 1, 1));
    CHECK(!r.gateway.add_instrument("", 1, 1));
    CHECK(!r.gateway.add_instrument(std::string(33, 'x'), 1, 1));
    CHECK(!r.gateway.add_instrument("A", 0, 1));
    const auto send = [&](std::string_view symbol, std::int64_t qty, std::int64_t price) { return r.gateway.send(symbol, Side::buy, qty, price).status; };
    CHECK(send("NOPE", 1, 25) == SendStatus::unknown_symbol);
    CHECK(send("ESZ6", 0, 25) == SendStatus::too_large);
    CHECK(send("ESZ6", 101, 25) == SendStatus::too_large);
    CHECK(send("ESZ6", 1, 26) == SendStatus::bad_price);
    CHECK(send("ESZ6", 1, 0) == SendStatus::bad_price);
    for (int i = 0; i < 3; ++i) CHECK(send("ESZ6", 100, 25) == SendStatus::sent);
    CHECK(send("ESZ6", 1, 25) == SendStatus::throttled);
    CHECK(!r.gateway.cancel(0));
    CHECK_EQ(r.transport.messages, 3);
    CHECK_EQ(r.gateway.open_orders(), 3);
}

TEST("no more than 1024 open orders") {
    Rig r;
    std::vector<std::uint64_t> ids;
    for (int i = 0; i < 1024; ++i) ids.push_back(r.gateway.send("ESZ6", Side::buy, 1, 25).id);
    CHECK(r.gateway.send("ESZ6", Side::buy, 1, 25).status == SendStatus::too_many_open);
    CHECK(r.gateway.on_closed(ids[500]));
    CHECK(!r.gateway.on_closed(ids[500]));
    const std::uint64_t id = r.gateway.send("ESZ6", Side::buy, 1, 25).id;
    CHECK(id != ids[500]);
    CHECK(!r.gateway.cancel(ids[500]));
    CHECK(r.gateway.cancel(id));
}

TEST("the throttle counts every message in the last second") {
    std::mt19937_64 rng(4);
    for (const std::size_t limit : {std::size_t{0}, std::size_t{1}, std::size_t{7}, std::size_t{300}}) {
        Rig r(limit);
        std::deque<std::uint64_t> sent;
        std::uint64_t last = 0;
        for (int i = 0; i < 5000; ++i) {
            r.clock.time += rng() % 8 == 0 ? rng() % 1'500'000'000 : rng() % 5'000'000;
            const std::uint64_t now = r.clock.time;
            while (!sent.empty() && now - sent.front() >= 1'000'000'000) sent.pop_front();
            if (last != 0 && rng() % 4 == 0) {
                CHECK(r.gateway.cancel(last));
                sent.push_back(now);
                r.gateway.on_closed(last);
                last = 0;
                continue;
            }
            const SendResult result = r.gateway.send("ESZ6", Side::buy, 1, 25);
            CHECK_EQ(result.status == SendStatus::sent, sent.size() < limit);
            if (result.id == 0) continue;
            sent.push_back(now);
            if (last != 0) r.gateway.on_closed(last);
            last = result.id;
        }
    }
}

TEST("the log keeps every line, in order") {
    FakeSink sink;
    std::string want;
    {
        FakeClock clock;
        FakeTransport transport(clock);
        Gateway gateway(clock, transport, sink, 1'000'000);
        gateway.add_instrument("ESZ6", 100, 25);
        std::mt19937 rng(8);
        for (int i = 0; i < 20'000; ++i) {
            clock.time += rng() % 1000;
            // The symbol's memory is used again, as with a receive buffer.
            std::string symbol = rng() % 3 ? "ESZ6" : "unknown-" + std::to_string(i) + std::string(rng() % 40, 'z');
            const SendResult result = gateway.send(symbol, i % 2 ? Side::buy : Side::sell, i % 120, 25);
            const std::string start = std::to_string(clock.time);
            want += start + " new " + std::to_string(result.id) + " " + symbol.substr(0, 32) + (i % 2 ? " buy " : " sell ") + std::to_string(i % 120) + " at 25: " +
                    std::string(name_of(result.status)) + "\n";
            if (result.id && rng() % 2) {
                gateway.cancel(result.id);
                want += start + " cancel " + std::to_string(result.id) + "\n";
            }
            gateway.on_closed(result.id);
            if (i < 10'000 && rng() % 500 == 0) {
                gateway.on_idle();
                CHECK_MSG(sink.text == want, "the log should be up to date after on_idle");
            }
        }
    }
    CHECK_MSG(sink.text == want, "the log should be complete once the gateway has gone");
}

TEST("the histogram's percentiles") {
    Histogram h;
    CHECK_EQ(h.percentile(1, 2), 0);
    for (std::uint64_t v = 1; v <= 100'000; ++v) h.add(v);
    for (const std::uint64_t p : {1, 100, 500, 990, 999}) {
        const std::uint64_t got = h.percentile(p, 1000);
        CHECK(got >= p * 100 && got <= p * 100 + p * 100 / 32 + 1);
    }
    CHECK_EQ(h.percentile(1, 1), 100'000);
}
