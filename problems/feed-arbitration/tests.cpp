#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <limits>
#include <map>
#include <random>
#include <string>
#include <tuple>
#include <vector>

using Seqs = std::vector<std::uint64_t>;

std::string text(Outcome o) {
    switch (o) {
        case Outcome::delivered: return "delivered";
        case Outcome::buffered: return "buffered";
        case Outcome::duplicate: return "duplicate";
        case Outcome::too_far: return "too_far";
    }
    return "an invalid outcome";
}
std::string text(const std::optional<Gap>& g) {
    if (!g) return "no gap";
    return std::to_string(g->first) + ".." + std::to_string(g->last) + (g->confirmed ? " confirmed" : " unconfirmed");
}

std::uint64_t data_for(std::uint64_t seq) { return seq * 10; }

// Wraps an arbiter, and checks the payload of everything it delivers.
struct Rig {
    FeedArbiter arb;
    Seqs out;
    Rig(std::uint64_t first, std::size_t window) : arb(first, window) {}
    auto sink() {
        return [this](const Packet& p) {
            CHECK_EQ(p.data, data_for(p.seq));
            out.push_back(p.seq);
        };
    }
    std::string a(std::uint64_t seq) { return text(arb.on_packet(Line::a, {seq, data_for(seq)}, sink())); }
    std::string b(std::uint64_t seq) { return text(arb.on_packet(Line::b, {seq, data_for(seq)}, sink())); }
    std::uint64_t lose(std::uint64_t seq) { return arb.declare_lost_before(seq, sink()); }
    std::string gap() { return text(arb.gap()); }
};

SAMPLE("line B fills a gap in line A") {
    Rig r(1, 8);
    CHECK_EQ(r.a(1), "delivered");
    CHECK_EQ(r.a(3), "buffered");
    CHECK_EQ(r.gap(), "2..2 unconfirmed");
    CHECK_EQ(r.b(1), "duplicate");
    CHECK_EQ(r.b(2), "delivered");
    CHECK_EQ(r.out, (Seqs{1, 2, 3}));
    CHECK_EQ(r.arb.next_seq(), 4);
    CHECK_EQ(r.arb.buffered(), 0);
    CHECK_EQ(r.gap(), "no gap");
}

SAMPLE("a gap on both lines is confirmed, then declared lost") {
    Rig r(4, 8);
    CHECK_EQ(r.a(6), "buffered");
    CHECK_EQ(r.b(6), "duplicate");
    CHECK_EQ(r.gap(), "4..5 confirmed");
    CHECK_EQ(r.lose(6), 2);
    CHECK_EQ(r.out, (Seqs{6}));
    CHECK_EQ(r.arb.next_seq(), 7);
}

TEST("starts at first_seq, and treats earlier packets as duplicates") {
    Rig r(100, 4);
    CHECK_EQ(r.arb.next_seq(), 100);
    CHECK_EQ(r.gap(), "no gap");
    CHECK_EQ(r.a(99), "duplicate");
    CHECK_EQ(r.b(0), "duplicate");
    CHECK_EQ(r.a(100), "delivered");
    CHECK_EQ(r.out, (Seqs{100}));
}

TEST("the window's edge is exact") {
    Rig r(10, 4);
    CHECK_EQ(r.a(14), "too_far");
    CHECK_EQ(r.arb.buffered(), 0);
    CHECK_EQ(r.gap(), "no gap");
    CHECK_EQ(r.a(13), "buffered");
    CHECK_EQ(r.a(12), "buffered");
    CHECK_EQ(r.a(11), "buffered");
    CHECK_EQ(r.arb.buffered(), 3);
    CHECK_EQ(r.a(10), "delivered");
    CHECK_EQ(r.out, (Seqs{10, 11, 12, 13}));
    CHECK_EQ(r.a(14), "delivered");
}

TEST("a window of 1 buffers nothing") {
    Rig r(0, 1);
    CHECK_EQ(r.a(1), "too_far");
    CHECK_EQ(r.a(0), "delivered");
    CHECK_EQ(r.b(1), "delivered");
    CHECK_EQ(r.lose(5), 3);
    CHECK_EQ(r.a(5), "delivered");
    CHECK_EQ(r.out, (Seqs{0, 1, 5}));
}

TEST("correct over many windows") {
    for (std::size_t window : {2u, 3u, 7u, 8u}) {
        Rig r(0, window);
        Seqs want;
        for (std::uint64_t s = 0; s < 500; s += 2) {
            CHECK_EQ(r.a(s + 1), "buffered");
            CHECK_EQ(r.b(s + 1), "duplicate");
            CHECK_EQ(r.b(s), "delivered");
            CHECK_EQ(r.a(s), "duplicate");
            want.push_back(s);
            want.push_back(s + 1);
        }
        CHECK_MSG(r.out == want, "the delivered packets are wrong");
    }
}

TEST("gap() reports only the first missing range") {
    Rig r(1, 16);
    r.a(9);
    CHECK_EQ(r.gap(), "1..8 unconfirmed");
    r.a(5);
    CHECK_EQ(r.gap(), "1..4 unconfirmed");
    r.a(1);
    CHECK_EQ(r.gap(), "2..4 unconfirmed");
    r.a(3);
    CHECK_EQ(r.gap(), "2..2 unconfirmed");
    r.a(2);
    CHECK_EQ(r.gap(), "4..4 unconfirmed");
    r.a(4);
    CHECK_EQ(r.gap(), "6..8 unconfirmed");
    CHECK_EQ(r.out, (Seqs{1, 2, 3, 4, 5}));
}

TEST("a gap is confirmed only when both lines pass its end") {
    Rig r(1, 16);
    r.a(4);
    r.a(5);
    CHECK_EQ(r.gap(), "1..3 unconfirmed");
    r.b(1);
    CHECK_EQ(r.gap(), "2..3 unconfirmed");
    r.b(2);
    CHECK_EQ(r.gap(), "3..3 unconfirmed");
    r.b(5);  // a duplicate still shows that B has moved on
    CHECK_EQ(r.gap(), "3..3 confirmed");
    r.a(3);
    CHECK_EQ(r.gap(), "no gap");
    r.a(8);
    CHECK_EQ(r.gap(), "6..7 unconfirmed");
    CHECK_EQ(r.b(1000), "too_far");  // so does a packet that is dropped
    CHECK_EQ(r.gap(), "6..7 confirmed");
}

TEST("an old packet doesn't move a line backwards") {
    Rig r(1, 16);
    r.a(5);
    r.b(5);
    CHECK_EQ(r.gap(), "1..4 confirmed");
    r.b(1);
    r.a(1);
    CHECK_EQ(r.gap(), "2..4 confirmed");
}

TEST("declaring a loss delivers what was buffered below it") {
    Rig r(3, 16);
    r.a(5);
    r.a(8);
    r.a(9);
    r.a(12);
    CHECK_EQ(r.lose(8), 4);  // 3, 4, 6 and 7
    CHECK_EQ(r.out, (Seqs{5, 8, 9}));
    CHECK_EQ(r.arb.next_seq(), 10);
    CHECK_EQ(r.arb.buffered(), 1);
    CHECK_EQ(r.gap(), "10..11 unconfirmed");
    CHECK_EQ(r.b(6), "duplicate");  // too late
}

TEST("declaring part of a gap lost") {
    Rig r(1, 16);
    r.a(6);
    CHECK_EQ(r.lose(4), 3);
    CHECK_EQ(r.gap(), "4..5 unconfirmed");
    CHECK_EQ(r.out.size(), 0);
    CHECK_EQ(r.lose(4), 0);
    CHECK_EQ(r.lose(1), 0);
    CHECK_EQ(r.b(4), "delivered");
    CHECK_EQ(r.b(5), "delivered");
    CHECK_EQ(r.out, (Seqs{4, 5, 6}));
}

TEST("a loss can be declared with nothing buffered") {
    Rig r(1, 4);
    CHECK_EQ(r.lose(11), 10);
    CHECK_EQ(r.arb.next_seq(), 11);
    CHECK_EQ(r.a(10), "duplicate");
    CHECK_EQ(r.a(12), "buffered");
    CHECK_EQ(r.a(11), "delivered");
}

TEST("a huge jump is quick") {
    Rig r(1, 8);
    r.a(3);
    const std::uint64_t far = std::uint64_t{1} << 60;
    CHECK_EQ(r.lose(far), far - 2);
    CHECK_EQ(r.out, (Seqs{3}));
    CHECK_EQ(r.arb.next_seq(), far);
    CHECK_EQ(r.arb.buffered(), 0);
    CHECK_EQ(r.a(far + 3), "buffered");
    CHECK_EQ(r.gap(), std::to_string(far) + ".." + std::to_string(far + 2) + " unconfirmed");
}

TEST("sequence numbers near the maximum") {
    const std::uint64_t top = std::numeric_limits<std::uint64_t>::max();
    Rig r(top - 10, 64);
    CHECK_EQ(r.a(top - 8), "buffered");
    CHECK_EQ(r.a(top - 9), "buffered");
    CHECK_EQ(r.b(top - 10), "delivered");
    CHECK_EQ(r.out, (Seqs{top - 10, top - 9, top - 8}));
    Rig low(1, 64);
    CHECK_EQ(low.a(top), "too_far");
}

TEST("nothing allocates after construction") {
    FeedArbiter arb(0, 64);
    std::uint64_t delivered = 0;
    const auto sink = [&](const Packet&) { ++delivered; };
    const auto before = jh::alloc_count();
    for (std::uint64_t s = 0; s < 6400; s += 64) {
        for (std::uint64_t i = 63; i > 0; --i) arb.on_packet(Line::a, {s + i, 0}, sink);
        (void)arb.gap();
        if (s % 128) arb.on_packet(Line::b, {s, 0}, sink);
        else arb.declare_lost_before(s + 1, sink);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(arb.next_seq(), 6400);
    CHECK_EQ(delivered, 6350);
}

// The simplest correct version: a map, and one step at a time.
struct Model {
    std::uint64_t next, window;
    std::uint64_t high[2] = {0, 0};
    std::map<std::uint64_t, bool> held;
    Seqs out;
    Model(std::uint64_t first, std::uint64_t w) : next(first), window(w) {}

    void run() {
        while (held.erase(next)) out.push_back(next++);
    }
    std::string packet(int line, std::uint64_t seq) {
        high[line] = std::max(high[line], seq);
        if (seq < next) return "duplicate";
        if (seq >= next + window) return "too_far";
        if (held.count(seq)) return "duplicate";
        const bool now = seq == next;
        held[seq] = true;
        run();
        return now ? "delivered" : "buffered";
    }
    std::uint64_t lose(std::uint64_t seq) {
        std::uint64_t lost = 0;
        for (; next < seq; ++next) {
            if (held.erase(next)) out.push_back(next);
            else ++lost;
        }
        run();
        return lost;
    }
    std::string gap() const {
        if (held.empty()) return "no gap";
        const auto last = held.begin()->first - 1;
        return text(std::optional<Gap>(Gap{next, last, high[0] > last && high[1] > last}));
    }
};

TEST("randomised: matches a simple model") {
    std::mt19937_64 rng(99);
    for (int round = 0; round < 300; ++round) {
        const std::uint64_t first = rng() % 50, window = 1 + rng() % 12;
        Rig r(first, window);
        Model m(first, window);
        for (int step = 0; step < 400; ++step) {
            const std::uint64_t low = m.next > 4 ? m.next - 4 : 0;
            if (rng() % 25 == 0) {
                const auto to = low + rng() % (window + 10);
                CHECK_EQ(r.lose(to), m.lose(to));
            } else {
                const auto seq = low + rng() % (window + 7);
                const int line = static_cast<int>(rng() % 2);
                CHECK_EQ(line ? r.b(seq) : r.a(seq), m.packet(line, seq));
            }
            CHECK_EQ(r.arb.next_seq(), m.next);
            CHECK_EQ(r.arb.buffered(), m.held.size());
            CHECK_EQ(r.gap(), m.gap());
        }
        CHECK_MSG(r.out == m.out, "the delivered packets don't match the model's");
    }
}

TEST("randomised: two lossy, reordered lines give every packet that arrived, once and in order") {
    struct Arrival { std::uint64_t time; Line line; std::uint64_t seq; };
    std::mt19937_64 rng(5);
    for (int round = 0; round < 50; ++round) {
        constexpr std::uint64_t n = 500;
        std::vector<Arrival> wire;
        std::vector<bool> arrived(n, false);
        for (Line line : {Line::a, Line::b})
            for (std::uint64_t s = 0; s < n; ++s)
                if (rng() % 10) {
                    wire.push_back({s * 10 + rng() % 40, line, s});
                    arrived[s] = true;
                }
        std::sort(wire.begin(), wire.end(), [](const Arrival& x, const Arrival& y) {
            return std::tie(x.time, x.line, x.seq) < std::tie(y.time, y.line, y.seq);
        });
        Rig r(0, 1000);
        for (const Arrival& p : wire) p.line == Line::a ? r.a(p.seq) : r.b(p.seq);
        const auto lost = r.lose(n);
        Seqs want;
        for (std::uint64_t s = 0; s < n; ++s) if (arrived[s]) want.push_back(s);
        CHECK_EQ(r.out.size(), want.size());
        CHECK_MSG(r.out == want, "the delivered packets are wrong");
        CHECK_EQ(lost, n - want.size());
    }
}
