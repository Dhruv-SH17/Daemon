// Runs the system against a simulated market, in two ways:
// 1. Trades with a simulated exchange over two lossy lines, then compares positions and cash with it.
// 2. Replays recorded packets through the threaded pipeline at a steady rate, and reports the latency.
//
// Usage: replay [packets] [nanoseconds between packets] [seed]
#include "exchange.hpp"
#include "pipeline.hpp"
#include "trading_system.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <thread>
#include <variant>
#include <vector>

constexpr std::size_t kInstruments = 3;
using Packet = std::vector<std::byte>;

// What arrives when a packet is sent on lines A and B, each of which loses 2% of them. Line B sometimes runs late.
class Lines {
public:
    explicit Lines(unsigned seed) : rng_(seed) {}

    template <class Receive>
    void send(const Packet& packet, Receive receive) {
        if (rng_() % 50) receive(packet);
        if (!late_.empty()) receive(late_), late_.clear();
        if (rng_() % 50 == 0) return;
        if (rng_() % 4 == 0) late_ = packet;
        else receive(packet);
    }

private:
    std::mt19937 rng_;
    Packet late_;
};

bool trade(std::size_t packets, unsigned seed) {
    SimExchange exchange(seed, kInstruments);
    TradingSystem<SimExchange> system(exchange, kInstruments, {}, {});
    Lines lines(seed + 1);
    std::uint64_t now = 1, fills = 0;
    for (std::size_t n = 0; n < packets; ++n) {
        now += 20'000;
        lines.send(exchange.next_packet(now), [&](const Packet& p) { system.on_packet(p, now); });
        system.on_timer(now);
        while (!exchange.events.empty()) {
            const OrderEvent event = exchange.events.front();
            exchange.events.pop_front();
            fills += std::holds_alternative<Filled>(event);
            system.on_order_event(event, now);
        }
    }

    std::printf("Trading: %zu packets, %llu lost for good, %llu messages sent, %llu fills\n", packets,
                static_cast<unsigned long long>(system.feed_stats().lost), static_cast<unsigned long long>(exchange.messages),
                static_cast<unsigned long long>(fills));
    bool agree = !system.orders().halted();
    for (Instrument i = 0; i < kInstruments; ++i) {
        const Bbo best = exchange.bbo(i);
        const double middle = static_cast<double>(best.bid + best.ask) / 2;
        const bool same = system.orders().position(i) == exchange.position(i) && system.strategy().position(i) == exchange.position(i)
                          && system.strategy().pnl(i, 0) == static_cast<double>(exchange.cash(i));
        agree = agree && same;
        std::printf("  instrument %u: position %lld, profit %.1f ticks, %s\n", unsigned{i}, static_cast<long long>(system.strategy().position(i)),
                    system.strategy().pnl(i, middle), same ? "agrees with the exchange" : "DISAGREES with the exchange");
    }
    return agree;
}

// Accepts every order and never fills one, so that the pipeline's thread shares nothing with the replay.
struct QuietGateway {
    void send(const NewOrder&) { ++sent; }
    void send(const CancelOrder& c) { ++sent, events.push_back(Cancelled{c.id}); }
    std::deque<OrderEvent> events;
    std::uint64_t sent = 0;
};

// Delivers the gateway's replies on the pipeline's thread, after each packet.
struct LiveSystem {
    void on_packet(std::span<const std::byte> packet, std::uint64_t now) { system.on_packet(packet, now), deliver(now); }
    void on_timer(std::uint64_t now) { system.on_timer(now), deliver(now); }
    void deliver(std::uint64_t now) {
        while (!gateway.events.empty()) {
            const OrderEvent event = gateway.events.front();
            gateway.events.pop_front();
            system.on_order_event(event, now);
        }
    }
    QuietGateway gateway;
    TradingSystem<QuietGateway> system{gateway, kInstruments, {}, {}};
};

void measure(std::size_t packets, std::uint64_t gap, unsigned seed) {
    // Recorded first, so that inventing the market isn't part of the measurement.
    std::vector<Packet> recorded;
    SimExchange market(seed, kInstruments);
    Lines lines(seed + 1);
    for (std::size_t n = 0; n < packets; ++n) lines.send(market.next_packet(n * gap), [&](const Packet& p) { recorded.push_back(p); });

    LiveSystem live;
    Pipeline<LiveSystem> pipeline(live);
    pipeline.start();
    std::uint64_t dropped = 0, due = now_ns();
    for (const Packet& p : recorded) {
        due += gap;
        while (now_ns() < due) {}
        // Measured from when the packet was due, not when it was sent, so that delays aren't hidden.
        if (!pipeline.publish(p, due)) ++dropped;
    }
    pipeline.stop();

    const LatencyHistogram& h = pipeline.latency();
    const auto ns = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
    std::printf("Latency: %llu packets, one every %llu ns, %llu dropped, %llu messages sent\n", ns(h.count()), ns(gap), ns(dropped), ns(live.gateway.sent));
    std::printf("  p50 %llu ns, p99 %llu ns, p99.9 %llu ns, worst %llu ns\n", ns(h.percentile(50)), ns(h.percentile(99)), ns(h.percentile(99.9)), ns(h.max()));
}

int main(int argc, char** argv) {
    const std::size_t packets = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200'000;
    const std::uint64_t gap = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 5'000;
    const unsigned seed = argc > 3 ? static_cast<unsigned>(std::strtoul(argv[3], nullptr, 10)) : 1;
    const bool agree = trade(packets, seed);
    if (std::thread::hardware_concurrency() < 2) std::puts("Latency: skipped, since it needs two CPUs");
    else measure(packets, gap, seed);
    return agree ? 0 : 1;
}
