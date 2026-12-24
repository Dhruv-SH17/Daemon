#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include "exchange.hpp"
#include "trading_system.hpp"
#include <cmath>
#include <memory>
#include <random>
#include <utility>

namespace {

using Bytes = std::vector<std::byte>;

// Remembers what it was given. Only the pipeline's thread uses it while that's running.
struct Recorder {
    std::vector<Bytes> packets;
    std::uint64_t timers = 0, last = 0;
    void on_packet(std::span<const std::byte> p, std::uint64_t now) {
        CHECK_MSG(now >= last, "the time went backwards");
        last = now;
        packets.emplace_back(p.begin(), p.end());
    }
    void on_timer(std::uint64_t now) {
        CHECK_MSG(now >= last, "the time went backwards");
        last = now, ++timers;
    }
};

Bytes packet(std::size_t size, int value) { return Bytes(size, static_cast<std::byte>(value)); }

// Compares each percentile with the sorted values.
void check_percentiles(std::vector<std::uint64_t> values, std::initializer_list<double> ps) {
    auto h = std::make_unique<LatencyHistogram>();
    for (std::uint64_t v : values) h->record(v);
    std::sort(values.begin(), values.end());
    CHECK_EQ(h->count(), values.size());
    CHECK_EQ(h->max(), values.back());
    for (double p : ps) {
        const auto rank = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(p * static_cast<double>(values.size()) / 100)));
        const std::uint64_t exact = values[rank - 1], got = h->percentile(p);
        const std::string what = "percentile(" + jh::show(p) + ") of " + std::to_string(values.size()) + " values is " + std::to_string(got) + ", but the exact value is " + std::to_string(exact);
        CHECK_MSG(got >= exact && got - exact <= exact / 16, what);
        CHECK_MSG(got <= h->max(), what + ", and max() is " + std::to_string(h->max()));
    }
}

template <class F>
bool wait_until(F&& done) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    while (!done()) {
        if (std::chrono::steady_clock::now() > end) return false;
        std::this_thread::yield();
    }
    return true;
}

}  // namespace

SAMPLE("small values are exact") {
    LatencyHistogram h;
    CHECK_EQ(h.percentile(50), 0);
    CHECK_EQ(h.max(), 0);
    for (std::uint64_t v : {9, 3, 12, 5}) h.record(v);
    CHECK_EQ(h.count(), 4);
    CHECK_EQ(h.max(), 12);
    CHECK_EQ(h.percentile(0), 3);
    CHECK_EQ(h.percentile(50), 5);
    CHECK_EQ(h.percentile(75), 9);
    CHECK_EQ(h.percentile(100), 12);
}

SAMPLE("packets are handled in order, and stop waits for them") {
    Recorder r;
    Pipeline<Recorder, 4> p(r);
    Bytes b = packet(3, 1);
    CHECK(p.publish(b, now_ns()));
    b = packet(5, 2);  // the first was copied
    CHECK(p.publish(b, now_ns()));
    p.start();
    p.stop();
    CHECK_EQ(r.packets.size(), 2);
    CHECK(r.packets[0] == packet(3, 1));
    CHECK(r.packets[1] == packet(5, 2));
    CHECK_EQ(p.latency().count(), 2);
}

TEST("percentiles are within 1/16 for values of every size") {
    std::mt19937_64 rng(1);
    std::vector<std::uint64_t> values;
    for (int i = 0; i < 10'007; ++i) values.push_back(rng() >> (rng() % 64));  // a prime count avoids rounding ties
    check_percentiles(values, {0, 1, 10, 25, 50, 75, 90, 99, 99.9, 100});
    for (auto& v : values) v = 500 + v % 5000;
    check_percentiles(values, {0, 1, 10, 25, 50, 75, 90, 99, 99.9, 100});
}

TEST("percentiles at the edges of the range") {
    for (int bit = 0; bit < 64; ++bit) {
        const std::uint64_t v = std::uint64_t{1} << bit;
        check_percentiles({v}, {0, 50, 100});
        check_percentiles({v - 1, v, v + 1}, {0, 40, 60, 100});
    }
    check_percentiles({0, ~std::uint64_t{0}}, {0, 50, 100});
    check_percentiles({~std::uint64_t{0} - 1, ~std::uint64_t{0}}, {0, 50, 100});
}

TEST("the histogram is small, and record doesn't allocate") {
    CHECK(sizeof(LatencyHistogram) <= 16 * 1024);
    auto h = std::make_unique<LatencyHistogram>();
    const auto before = jh::alloc_count();
    for (std::uint64_t i = 0; i < 100'000; ++i) h->record(i * i * i);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(h->count(), 100'000);
}

TEST("publish refuses packets when full or too large, and never allocates") {
    Recorder r;
    Pipeline<Recorder, 4> p(r);
    const Bytes largest = packet(kMaxPacket, 7), too_large = packet(kMaxPacket + 1, 8), small = packet(1, 9);
    const auto before = jh::alloc_count();
    CHECK(!p.publish(too_large, now_ns()));
    CHECK(p.publish(largest, now_ns()));
    CHECK(p.publish({}, now_ns()));
    CHECK(p.publish(small, now_ns()));
    CHECK(p.publish(small, now_ns()));
    CHECK(!p.publish(small, now_ns()));
    CHECK_EQ(jh::alloc_count() - before, 0);
    p.start();
    p.stop();
    CHECK_EQ(r.packets.size(), 4);
    CHECK(r.packets[0] == largest);
    CHECK(r.packets[1].empty());
    CHECK_EQ(p.latency().count(), 4);
    CHECK(p.publish(small, now_ns()));  // there's room again
}

TEST("starting, stopping and restarting") {
    Recorder r;
    {
        Pipeline<Recorder, 8> p(r);
        p.stop();
        for (int round = 0; round < 50; ++round) {
            CHECK(p.publish(packet(2, round), now_ns()));
            p.start();
            p.start();
            CHECK(p.publish(packet(3, round), now_ns()));
            p.stop();
            p.stop();
            CHECK_EQ(r.packets.size(), static_cast<std::size_t>(2 * round + 2));
        }
        CHECK_EQ(p.latency().count(), 100);
        p.start();
        CHECK(p.publish(packet(4, 1), now_ns()));
    }
    CHECK_EQ(r.packets.size(), 101);  // the destructor stops it too
    for (std::size_t i = 0; i < 100; ++i) CHECK(r.packets[i] == packet(2 + i % 2, static_cast<int>(i / 2)));
}

TEST("latency includes the time spent in the queue") {
    struct Slow {
        void on_packet(std::span<const std::byte>, std::uint64_t) { std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
        void on_timer(std::uint64_t) {}
    } slow;
    Pipeline<Slow, 16> p(slow);
    for (int i = 0; i < 10; ++i) CHECK(p.publish(packet(1, i), now_ns()));
    p.start();
    p.stop();
    // The first waits for no one, and the last waits for the 9 before it.
    CHECK_MSG(p.latency().percentile(0) >= 5'000'000, "the time in on_packet wasn't counted");
    CHECK_MSG(p.latency().max() >= 50'000'000, "the time spent waiting in the queue wasn't counted");
}

THREAD_TEST("the timer is called while there are no packets") {
    struct Timers {
        std::atomic<int> count{0};
        void on_packet(std::span<const std::byte>, std::uint64_t) {}
        void on_timer(std::uint64_t now) { count += now > 0; }
    } t;
    Pipeline<Timers, 4> p(t);
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    CHECK_EQ(t.count.load(), 0);
    p.start();
    CHECK_MSG(wait_until([&] { return t.count >= 100; }), "on_timer was hardly called");
    p.stop();
    const int after = t.count;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    CHECK_EQ(t.count.load(), after);
}

THREAD_TEST("a packet keeps its place until it has been handled") {
    struct Held {
        std::atomic<bool> entered{false}, leave{false};
        std::vector<int> seen;
        void on_packet(std::span<const std::byte> p, std::uint64_t) {
            entered = true;
            while (!leave) std::this_thread::yield();
            seen.push_back(std::to_integer<int>(p[0]));
        }
        void on_timer(std::uint64_t) {}
    } h;
    Pipeline<Held, 2> p(h);
    p.start();
    CHECK(p.publish(packet(100, 1), now_ns()));
    CHECK_MSG(wait_until([&] { return h.entered.load(); }), "the packet was never handled");
    CHECK(p.publish(packet(100, 2), now_ns()));
    const bool third = p.publish(packet(100, 3), now_ns());
    h.leave = true;
    p.stop();
    CHECK_MSG(!third, "publish reused a slot that on_packet was still reading");
    CHECK_EQ(h.seen, (std::vector<int>{1, 2}));
}

THREAD_TEST("every packet crosses intact, and in order") {
    struct Counter {
        std::uint64_t next = 0;
        void on_packet(std::span<const std::byte> p, std::uint64_t) {
            CHECK_EQ(p.size(), 8 + next % 100);
            std::uint64_t v;
            std::memcpy(&v, p.data(), 8);
            CHECK_EQ(v, next);
            ++next;
        }
        void on_timer(std::uint64_t) {}
    } c;
    Pipeline<Counter, 16> p(c);
    p.start();
    std::vector<std::byte> bytes(200);
    constexpr std::uint64_t N = 30'000;
    for (std::uint64_t i = 0; i < N; ++i) {
        std::memcpy(bytes.data(), &i, 8);
        while (!p.publish(std::span(bytes.data(), 8 + i % 100), now_ns())) std::this_thread::yield();
    }
    p.stop();
    CHECK_EQ(c.next, N);
    CHECK_EQ(p.latency().count(), N);
}

namespace {

// Fills every order when the next packet arrives. It runs on the pipeline's thread, like the system.
struct Live {
    std::vector<NewOrder> sent;
    std::vector<std::int64_t> position = std::vector<std::int64_t>(3);
    std::uint64_t fills = 0;
    TradingSystem<Live> system{*this, 3, {}, {}};

    void send(const NewOrder& o) { sent.push_back(o); }
    void send(const CancelOrder&) {}  // too late: the order is about to fill

    void on_packet(std::span<const std::byte> p, std::uint64_t now) {
        const std::vector<NewOrder> filled = std::exchange(sent, {});
        system.on_packet(p, now);
        for (const NewOrder& o : filled) {
            position[o.instrument] += o.side == Side::buy ? o.qty : -o.qty;
            ++fills;
            system.on_order_event(Filled{o.id, o.price, o.qty}, now);
        }
    }
    void on_timer(std::uint64_t now) { system.on_timer(now); }
};

// Replays a market into a running pipeline, with a pause between packets.
template <std::size_t Capacity>
void replay(Pipeline<Live, Capacity>& p, Live& live, int packets, std::uint64_t pause) {
    SimExchange exchange(5, 3);
    std::vector<Bytes> market;
    for (int i = 0; i < packets; ++i) market.push_back(exchange.next_packet(static_cast<std::uint64_t>(i)));
    p.start();
    std::uint64_t next = now_ns();
    for (const Bytes& b : market) {
        while (now_ns() < next) {}
        while (!p.publish(b, now_ns())) std::this_thread::yield();
        next = now_ns() + pause;
    }
    p.stop();
    CHECK_EQ(p.latency().count(), market.size());
    CHECK_EQ(live.system.feed_stats().delivered, market.size());
    CHECK(!live.system.orders().halted());
    CHECK_MSG(live.fills > 0, "nothing was traded");
    for (Instrument i = 0; i < 3; ++i) {
        CHECK_MSG(live.system.books().bbo(i) == exchange.bbo(i), "a book has the wrong best prices");
        CHECK_EQ(live.system.orders().position(i), live.position[i]);
        CHECK_EQ(live.system.strategy().position(i), live.position[i]);
    }
}

}  // namespace

THREAD_TEST("the whole system trades on the pipeline's thread") {
    Live live;
    Pipeline<Live, 64> p(live);
    replay(p, live, 3000, 0);
}

PERF_TEST("latency from arrival to decision, with a packet every 10 microseconds") {
    Live live;
    auto p = std::make_unique<Pipeline<Live>>(live);
    replay(*p, live, 50'000, 10'000);
    const LatencyHistogram& h = p->latency();
    jh::metric("p50", static_cast<double>(h.percentile(50)), "ns");
    jh::metric("p99", static_cast<double>(h.percentile(99)), "ns");
    jh::metric("p99.9", static_cast<double>(h.percentile(99.9)), "ns");
    jh::metric("max", static_cast<double>(h.max()), "ns");
}
