#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <memory>
#include <random>
#include <utility>

using S = std::string;
using u64 = std::uint64_t;

// Records every call as text, so that the order of different calls is checked too.
struct Log {
    S text;
    void on_message(u64 seq, std::string_view p) { text += "msg " + std::to_string(seq) + "=" + S(p) + "; "; }
    void on_nak(u64 first, u64 count) { text += "nak " + std::to_string(first) + "+" + std::to_string(count) + "; "; }
    void on_lost(u64 first, u64 count) { text += "lost " + std::to_string(first) + "+" + std::to_string(count) + "; "; }
    S take() { return std::exchange(text, {}); }
};
struct Rig {
    NakReceiver r;
    Log log;
    explicit Rig(const Config& c) : r(c) {}
    S data(u64 now, u64 seq, const S& p) {
        // The payload is freed before the next call, so a receiver that keeps the view is caught.
        auto copy = std::make_unique<char[]>(p.size() + 1);
        std::copy(p.begin(), p.end(), copy.get());
        r.on_data(now, seq, std::string_view(copy.get(), p.size()), log);
        return log.take();
    }
    S beat(u64 now, u64 next) { r.on_heartbeat(now, next); return log.take(); }
    S timer(u64 now) { r.on_timer(now, log); return log.take(); }
    u64 deadline() { return r.next_deadline().value_or(0); }  // 0 means none in these tests
};
static Config config(std::size_t window = 100, u64 delay = 10, u64 retry = 100, int naks = 2, u64 count = 50, u64 first = 1) {
    return {first, window, delay, retry, naks, count};
}

SAMPLE("the example") {
    Rig t(config());
    CHECK_EQ(t.data(0, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.data(5, 4, "d"), S(""));
    CHECK_EQ(t.deadline(), 15u);
    CHECK_EQ(t.timer(15), S("nak 2+2; "));
    CHECK_EQ(t.data(40, 2, "b"), S("msg 2=b; "));
    CHECK_EQ(t.r.next_seq(), 3u);
    CHECK_EQ(t.timer(115), S("nak 3+1; "));
    CHECK_EQ(t.timer(215), S("lost 3+1; msg 4=d; "));
    CHECK_EQ(t.r.next_seq(), 5u);
    CHECK(!t.r.next_deadline());
}

SAMPLE("reordering alone causes no requests") {
    Rig t(config());
    CHECK_EQ(t.data(0, 2, "b"), S(""));
    CHECK_EQ(t.timer(9), S(""));
    CHECK_EQ(t.data(9, 1, "a"), S("msg 1=a; msg 2=b; "));
    CHECK_EQ(t.timer(1000), S(""));
}

SAMPLE("a heartbeat reveals a loss at the end") {
    Rig t(config());
    CHECK_EQ(t.data(0, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.beat(50, 2), S(""));
    CHECK(!t.r.next_deadline());
    CHECK_EQ(t.beat(60, 4), S(""));
    CHECK_EQ(t.deadline(), 70u);
    CHECK_EQ(t.timer(70), S("nak 2+2; "));
}

TEST("nothing has happened yet") {
    Rig t(config(4, 1, 1, 1, 1, 77));
    CHECK_EQ(t.r.next_seq(), 77u);
    CHECK(!t.r.next_deadline());
    CHECK_EQ(t.timer(1000), S(""));
}

TEST("duplicates and old data") {
    Rig t(config());
    CHECK_EQ(t.data(0, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.data(1, 1, "x"), S(""));
    CHECK_EQ(t.data(2, 0, "x"), S(""));
    CHECK_EQ(t.data(3, 3, "c"), S(""));
    CHECK_EQ(t.data(4, 3, "x"), S(""));
    CHECK_EQ(t.deadline(), 13u);
    CHECK_EQ(t.data(5, 2, "b"), S("msg 2=b; msg 3=c; "));
}

TEST("new data doesn't postpone an earlier gap") {
    Rig t(config());
    t.data(0, 2, "b");
    t.data(5, 4, "d");
    t.data(8, 6, "f");
    t.beat(9, 7);
    CHECK_EQ(t.deadline(), 10u);
    CHECK_EQ(t.timer(10), S("nak 1+1; "));
    CHECK_EQ(t.deadline(), 15u);
    CHECK_EQ(t.timer(18), S("nak 3+1; nak 5+1; "));
    CHECK_EQ(t.deadline(), 110u);
}

TEST("neighbours found at different times share a request") {
    Rig t(config());
    t.beat(0, 3);
    t.beat(4, 6);
    CHECK_EQ(t.timer(12), S("nak 1+2; "));
    CHECK_EQ(t.timer(112), S("nak 1+5; "));
    CHECK_EQ(t.deadline(), 212u);
}

TEST("long runs are split, and full requests come first") {
    Rig t(config(100, 0, 10, 1, 4));
    t.data(0, 11, "k");
    t.beat(0, 14);
    CHECK_EQ(t.timer(0), S("nak 1+4; nak 5+4; nak 9+2; nak 12+2; "));
    CHECK_EQ(t.timer(9), S(""));
    CHECK_EQ(t.timer(10), S("lost 1+10; msg 11=k; lost 12+2; "));
    CHECK_EQ(t.r.next_seq(), 14u);
}

TEST("losses come before requests") {
    Rig t(config(100, 0, 100, 1));
    t.data(0, 2, "b");
    CHECK_EQ(t.timer(0), S("nak 1+1; "));
    t.data(50, 5, "e");
    CHECK_EQ(t.timer(100), S("lost 1+1; msg 2=b; nak 3+2; "));
    CHECK_EQ(t.data(150, 4, "d"), S(""));
    CHECK_EQ(t.timer(200), S("lost 3+1; msg 4=d; msg 5=e; "));
}

TEST("the last request gets a full interval to be answered") {
    Rig t(config(100, 0, 100, 2));
    t.data(0, 2, "b");
    CHECK_EQ(t.timer(0), S("nak 1+1; "));
    CHECK_EQ(t.timer(100), S("nak 1+1; "));
    CHECK_EQ(t.timer(199), S(""));
    CHECK_EQ(t.data(199, 1, "a"), S("msg 1=a; msg 2=b; "));
}

TEST("a late timer asks once, and restarts the interval from now") {
    Rig t(config());
    t.data(0, 2, "b");
    CHECK_EQ(t.timer(5000), S("nak 1+1; "));
    CHECK_EQ(t.deadline(), 5100u);
    CHECK_EQ(t.timer(5000), S(""));
}

TEST("no requests allowed") {
    Rig t(config(100, 10, 100, 0));
    t.data(0, 3, "c");
    CHECK_EQ(t.timer(9), S(""));
    CHECK_EQ(t.timer(10), S("lost 1+2; msg 3=c; "));
}

TEST("data that arrives after its loss is ignored") {
    Rig t(config(100, 0, 1, 0));
    t.data(0, 2, "b");
    CHECK_EQ(t.timer(0), S("lost 1+1; msg 2=b; "));
    CHECK_EQ(t.data(1, 1, "a"), S(""));
    CHECK_EQ(t.r.next_seq(), 3u);
}

TEST("the window's edge") {
    Rig t(config(4, 0, 100, 5));
    CHECK_EQ(t.data(0, 4, "d"), S(""));
    CHECK_EQ(t.data(0, 5, "e"), S(""));  // 5 is 4 ahead of 1: dropped
    CHECK_EQ(t.timer(0), S("nak 1+3; "));
    CHECK_EQ(t.data(1, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.deadline(), 100u);
    CHECK_EQ(t.data(2, 6, "f"), S(""));  // dropped, but 5 is known now
    CHECK_EQ(t.deadline(), 2u);
    CHECK_EQ(t.timer(2), S("nak 5+1; "));
}

TEST("data beyond the window shows that everything inside it is missing") {
    Rig t(config(4, 7, 100, 5));
    CHECK_EQ(t.data(10, 1'000'000'000'000, "z"), S(""));
    CHECK_EQ(t.deadline(), 17u);
    CHECK_EQ(t.timer(17), S("nak 1+4; "));
    CHECK_EQ(t.data(18, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.timer(50), S(""));
}

TEST("a window of one") {
    Rig t(config(1, 0, 10, 1));
    CHECK_EQ(t.data(0, 1, "a"), S("msg 1=a; "));
    CHECK_EQ(t.data(0, 3, "c"), S(""));
    CHECK_EQ(t.timer(0), S("nak 2+1; "));
    CHECK_EQ(t.data(1, 2, "b"), S("msg 2=b; "));
    CHECK_EQ(t.data(2, 3, "c"), S("msg 3=c; "));
}

TEST("enormous jumps cost no more than the window") {
    Rig t(config(16, 0, 1, 1, 64));
    const u64 far = 1ull << 61;
    for (int i = 0; i < 1000; ++i) {
        t.beat(static_cast<u64>(i), far);
        t.timer(static_cast<u64>(i));
    }
    CHECK(t.r.next_seq() < 20000);
}

TEST("payloads survive until they're delivered") {
    Rig t(config(64));
    S expected;
    for (u64 s = 40; s >= 2; --s) t.data(0, s, S(100, static_cast<char>('a' + s % 26)));
    for (u64 s = 1; s <= 40; ++s) expected += "msg " + std::to_string(s) + "=" + S(100, static_cast<char>('a' + s % 26)) + "; ";
    CHECK_EQ(t.data(0, 1, S(100, 'b')), expected);
}

// A direct translation of the rules, with a map entry for each known message.
struct Model {
    struct Entry { bool held; int naks; u64 due; S payload; };
    Config c;
    std::map<u64, Entry> known;
    u64 next, end;
    S out;
    explicit Model(const Config& config) : c(config), next(config.first_seq), end(config.first_seq) {}
    void extend(u64 now, u64 to) {
        for (to = std::min(to, next + c.window); end < to; ++end) known[end] = {false, 0, now + c.nak_delay, {}};
    }
    void drain() {
        while (known.count(next) && known[next].held) {
            out += "msg " + std::to_string(next) + "=" + known[next].payload + "; ";
            known.erase(next++);
        }
    }
    void data(u64 now, u64 seq, const S& p) {
        if (seq < next) return;
        const bool far = seq - next >= c.window;
        extend(now, seq + 1);
        if (far || known[seq].held) return;
        known[seq] = {true, 0, 0, p};
        drain();
    }
    void timer(u64 now) {
        auto lost = [&] { return known.count(next) && !known[next].held && known[next].due <= now && known[next].naks >= c.max_naks; };
        while (lost()) {
            const u64 first = next;
            while (lost()) known.erase(next++);
            out += "lost " + std::to_string(first) + "+" + std::to_string(next - first) + "; ";
            drain();
        }
        std::vector<u64> due;
        for (auto& [seq, e] : known)
            if (!e.held && e.due <= now) { due.push_back(seq); ++e.naks; e.due = now + c.retry_interval; }
        for (std::size_t i = 0; i < due.size();) {
            std::size_t n = 1;
            while (i + n < due.size() && due[i + n] == due[i] + n && n < c.max_nak_count) ++n;
            out += "nak " + std::to_string(due[i]) + "+" + std::to_string(n) + "; ";
            i += n;
        }
    }
    u64 deadline() const {
        u64 d = 0;
        for (const auto& [seq, e] : known) if (!e.held && (d == 0 || e.due < d)) d = e.due;
        return d;
    }
};

TEST("random traffic matches a simple model") {
    std::mt19937 rng(60);
    for (int round = 0; round < 300; ++round) {
        const Config c{1 + rng() % 5, 1 + rng() % 20, 1 + rng() % 10, 1 + rng() % 20, static_cast<int>(rng() % 4), 1 + rng() % 5};
        Rig t(c);
        Model m(c);
        u64 now = 1, sent = c.first_seq;
        for (int i = 0; i < 300; ++i) {
            now += rng() % 4;
            S got;
            switch (rng() % 5) {
            case 0: case 1: sent += rng() % 3; [[fallthrough]];
            case 2: {
                const u64 back = rng() % 12, seq = sent > back ? sent - back : 0;
                const S p = "p" + std::to_string(i);
                got = t.data(now, seq, p);
                m.data(now, seq, p);
                break;
            }
            case 3: {
                const u64 to = sent + rng() % 3;
                got = t.beat(now, to);
                m.extend(now, to);
                break;
            }
            default: got = t.timer(now); m.timer(now);
            }
            CHECK_EQ(got, std::exchange(m.out, {}));
            CHECK_EQ(t.r.next_seq(), m.next);
            CHECK_EQ(t.deadline(), m.deadline());
        }
    }
}

TEST("over a lossy link with a retransmitting sender, everything arrives") {
    std::mt19937 rng(61);
    const u64 total = 3000;
    struct Collector {
        std::vector<std::pair<u64, u64>> naks;
        u64 delivered = 0, lost = 0;
        void on_message(u64 seq, std::string_view p) { CHECK_EQ(seq, ++delivered); CHECK_EQ(S(p), std::to_string(seq * 3)); }
        void on_nak(u64 f, u64 n) { naks.emplace_back(f, n); }
        void on_lost(u64, u64 n) { lost += n; }
    } h;
    NakReceiver r(config(512, 5, 40, 30, 16));
    std::multimap<u64, u64> flying;  // arrival time, sequence number
    auto transmit = [&](u64 now, u64 seq) { if (rng() % 10 >= 3) flying.emplace(now + 1 + rng() % 10, seq); };
    u64 sent = 1, now = 0;
    for (; h.delivered < total && now < 200'000; ++now) {
        if (sent <= total && now % 4 == 0) transmit(now, sent++);
        if (now % 50 == 0) r.on_heartbeat(now, sent);
        while (!flying.empty() && flying.begin()->first <= now) {
            const u64 seq = flying.begin()->second;
            flying.erase(flying.begin());
            r.on_data(now, seq, std::to_string(seq * 3), h);
        }
        if (auto d = r.next_deadline(); d && *d <= now) r.on_timer(now, h);
        for (auto [first, count] : std::exchange(h.naks, {}))
            for (u64 s = first; s < first + count; ++s) { CHECK(s < sent); transmit(now, s); }
    }
    CHECK_EQ(h.lost, 0u);
    CHECK_EQ(h.delivered, total);
}
