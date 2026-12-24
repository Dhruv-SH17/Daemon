#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include "exchange.hpp"
#include <map>
#include <memory>
#include <random>
#include <set>

using Bytes = std::vector<std::byte>;
using Log = std::vector<std::string>;

// Writes down everything it's told, one line for each call.
struct Recorder {
    Log log;
    void line(char type, Instrument i, std::uint64_t time, const std::string& rest = "") {
        log.push_back(std::string(1, type) + " " + std::to_string(i) + " t" + std::to_string(time) + rest);
    }
    static std::string n(std::int64_t v) { return " " + std::to_string(v); }
    static std::string id(std::uint64_t v) { return " #" + std::to_string(v); }
    void on(const AddOrder& m) { line('A', m.instrument, m.time, id(m.id) + (m.side == Side::buy ? " buy" : " sell") + n(m.qty) + " at" + n(m.price)); }
    void on(const Execute& m) { line('E', m.instrument, m.time, id(m.id) + n(m.qty)); }
    void on(const Reduce& m) { line('X', m.instrument, m.time, id(m.id) + n(m.qty)); }
    void on(const Delete& m) { line('D', m.instrument, m.time, id(m.id)); }
    void on(const RefreshBegin& m) { line('R', m.instrument, m.time); }
    void on(const RefreshEnd& m) { line('F', m.instrument, m.time); }
    void on_gap() { log.push_back("gap"); }
};

// Only counts, so it never allocates.
struct Counter {
    std::uint64_t messages = 0, gaps = 0;
    template <class M> void on(const M&) { ++messages; }
    void on_gap() { ++gaps; }
};

// A packet with one message, a Delete whose id is the sequence number.
static Bytes packet(std::uint64_t seq) { return PacketWriter(seq).add(Delete{1, 5, seq}).bytes(); }
static std::string line_of(std::uint64_t seq) { return "D 1 t5 #" + std::to_string(seq); }

static Bytes hex(std::string_view text) {
    Bytes out;
    std::string digits;
    for (char c : text) {
        if (c == ' ') continue;
        digits += c;
        if (digits.size() == 2) out.push_back(static_cast<std::byte>(std::stoi(digits, nullptr, 16))), digits.clear();
    }
    return out;
}

static std::string text(const FeedStats& s) {
    return "delivered " + std::to_string(s.delivered) + ", duplicates " + std::to_string(s.duplicates) + ", too_far " + std::to_string(s.too_far) +
           ", malformed " + std::to_string(s.malformed) + ", lost " + std::to_string(s.lost);
}

SAMPLE("decodes a packet byte by byte") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(hex("0000000000000001 0002"
                       "0020 41 0003 0000000000000102 0000000000000007 42 0000000A FFFFFFFFFFFFFFFE"
                       "0017 45 0003 0000000000000103 0000000000000007 00000004"));
    CHECK_EQ(r.log, (Log{"A 3 t258 #7 buy 10 at -2", "E 3 t259 #7 4"}));
    CHECK_EQ(feed.next_seq(), 2);
    CHECK_EQ(feed.stats().delivered, 1);
}

SAMPLE("the example: order, duplicates and giving up") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(packet(1));
    feed.on_packet(packet(3));
    CHECK(feed.waiting());
    CHECK_EQ(feed.next_seq(), 2);
    CHECK_EQ(r.log, (Log{line_of(1)}));
    feed.on_packet(packet(1));
    feed.on_packet(packet(2));
    CHECK(!feed.waiting());
    CHECK_EQ(r.log, (Log{line_of(1), line_of(2), line_of(3)}));
    feed.on_packet(packet(6));
    feed.give_up();
    CHECK_EQ(r.log, (Log{line_of(1), line_of(2), line_of(3), "gap", line_of(6)}));
    CHECK_EQ(feed.next_seq(), 7);
    CHECK_EQ(text(feed.stats()), "delivered 4, duplicates 1, too_far 0, malformed 0, lost 2");
}

SAMPLE("a malformed packet is dropped whole") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    Bytes bad = PacketWriter(1).add(Delete{1, 5, 1}).add(Delete{1, 5, 2}).bytes();
    bad.pop_back();
    feed.on_packet(bad);
    CHECK_EQ(r.log, Log{});
    CHECK_EQ(feed.next_seq(), 1);
    CHECK_EQ(feed.stats().malformed, 1);
    feed.on_packet(packet(1));
    CHECK_EQ(r.log, (Log{line_of(1)}));
}

TEST("every type, with extreme values") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    const std::uint64_t big = ~std::uint64_t{0};
    feed.on_packet(PacketWriter(1)
        .add(AddOrder{65535, big, big, Side::sell, 2147483647, INT64_MIN})
        .add(AddOrder{0, 0, 0x8000000000000001, Side::buy, -5, INT64_MAX})
        .add(Execute{256, 1, 0x0102030405060708, 0x01020304}).add(Reduce{1, 2, 3, -1}).add(Delete{2, 3, 4}).add(RefreshBegin{3, 4}).add(RefreshEnd{4, 5}).bytes());
    CHECK_EQ(r.log, (Log{
        "A 65535 t18446744073709551615 #18446744073709551615 sell 2147483647 at -9223372036854775808",
        "A 0 t0 #9223372036854775809 buy -5 at 9223372036854775807",
        "E 256 t1 #72623859790382856 16909060", "X 1 t2 #3 -1", "D 2 t3 #4", "R 3 t4", "F 4 t5"}));
}

TEST("longer messages and unknown types are tolerated") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(hex("0000000000000001 0004"
                       "0001 5A"
                       "0016 44 0001 0000000000000005 0000000000000009 AABBCC"
                       "0005 00 41424344"
                       "000D 52 0002 0000000000000006 4141"));
    CHECK_EQ(r.log, (Log{"D 1 t5 #9", "R 2 t6"}));
    feed.on_packet(hex("0000000000000002 0000"));
    CHECK_EQ(feed.next_seq(), 3);
    CHECK_EQ(text(feed.stats()), "delivered 2, duplicates 0, too_far 0, malformed 0, lost 0");
}

TEST("each kind of malformed packet") {
    const std::vector<std::pair<const char*, Bytes>> cases = {
        {"empty", {}},
        {"9 bytes", hex("0000000000000001 00")},
        {"a missing message", hex("0000000000000001 0001")},
        {"half a length", hex("0000000000000001 0001 00")},
        {"a length and no message", hex("0000000000000001 0001 0001")},
        {"a length of 0", hex("0000000000000001 0001 0000")},
        {"a length of 0, then more", hex("0000000000000001 0002 0000 0001 5A")},
        {"a length past the end", hex("0000000000000001 0001 000C 52 0001 0000000000000005")},
        {"a length of 65535", hex("0000000000000001 0001 FFFF 5A")},
        {"a short refresh", hex("0000000000000001 0001 000A 52 0001 00000000000005")},
        {"a short delete", hex("0000000000000001 0001 0012 44 0001 0000000000000005 00000000000009")},
        {"a short execute", hex("0000000000000001 0001 0016 45 0001 0000000000000005 0000000000000009 000001")},
        {"a short add", hex("0000000000000001 0001 001F 41 0001 0000000000000005 0000000000000009 42 00000001 00000000000001")},
        {"side b", hex("0000000000000001 0001 0020 41 0001 0000000000000005 0000000000000009 62 00000001 0000000000000001")},
        {"bytes left over", hex("0000000000000001 0001 0001 5A 00")},
        {"bytes left over with no messages", hex("0000000000000001 0000 00")},
    };
    Recorder r;
    FeedHandler<Recorder> feed(r);
    std::uint64_t n = 0;
    for (const auto& [name, bytes] : cases) {
        feed.on_packet(bytes);
        CHECK_MSG(feed.stats().malformed == ++n, std::string("not counted as malformed: ") + name);
        CHECK_MSG(r.log.empty() && feed.next_seq() == 1 && !feed.waiting(), std::string("had an effect: ") + name);
    }
}

TEST("1,400 bytes is allowed, and 1,401 isn't") {
    for (std::size_t size : {kMaxPacket, kMaxPacket + 1}) {
        Counter c;
        FeedHandler<Counter> feed(c);
        Bytes b = hex("0000000000000001 0001 0000 5A");
        b.resize(size);
        b[10] = static_cast<std::byte>((size - 12) >> 8), b[11] = static_cast<std::byte>(size - 12);
        feed.on_packet(b);
        CHECK_EQ(feed.stats().malformed, size > kMaxPacket ? 1 : 0);
        CHECK_EQ(feed.stats().delivered, size > kMaxPacket ? 0 : 1);
    }
}

TEST("malformed is checked before the sequence number") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(packet(1));
    for (std::uint64_t seq : {0, 1, 5, 5000}) {
        Bytes bad = packet(seq);
        bad.push_back(std::byte{0});
        feed.on_packet(bad);
    }
    CHECK_EQ(text(feed.stats()), "delivered 1, duplicates 0, too_far 0, malformed 4, lost 0");
    CHECK(!feed.waiting());
}

TEST("255 ahead is held") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(packet(0));  // numbers start at 1
    feed.on_packet(packet(256));
    CHECK(feed.waiting());
    CHECK_EQ(feed.next_seq(), 1);
    feed.on_packet(packet(1));
    CHECK(feed.waiting());
    feed.on_packet(packet(257));  // 255 ahead of 2
    CHECK_EQ(text(feed.stats()), "delivered 1, duplicates 1, too_far 0, malformed 0, lost 0");
    for (std::uint64_t s = 255; s >= 2; --s) feed.on_packet(packet(s));
    CHECK(!feed.waiting());
    CHECK_EQ(feed.next_seq(), 258);
    CHECK_EQ(r.log.size(), 257);
    for (std::uint64_t s = 1; s <= 257; ++s) CHECK_EQ(r.log[s - 1], line_of(s));
}

TEST("256 ahead is skipped to, and the feed carries on") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(packet(1));
    feed.on_packet(packet(258));
    CHECK_EQ(r.log, (Log{line_of(1), "gap", line_of(258)}));
    CHECK(!feed.waiting());
    CHECK_EQ(feed.next_seq(), 259);
    CHECK_EQ(text(feed.stats()), "delivered 2, duplicates 0, too_far 1, malformed 0, lost 256");
    feed.on_packet(packet(100));  // too late
    feed.on_packet(packet(260));
    feed.on_packet(packet(259));
    CHECK_EQ(r.log, (Log{line_of(1), "gap", line_of(258), line_of(259), line_of(260)}));
    CHECK_EQ(text(feed.stats()), "delivered 4, duplicates 1, too_far 1, malformed 0, lost 256");
}

TEST("held packets are delivered before skipping ahead") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    for (std::uint64_t s : {9, 4, 3, 256}) feed.on_packet(packet(s));
    CHECK_EQ(r.log, Log{});
    feed.on_packet(packet(1000));
    CHECK_EQ(r.log, (Log{"gap", line_of(3), line_of(4), "gap", line_of(9), "gap", line_of(256), "gap", line_of(1000)}));
    CHECK(!feed.waiting());
    CHECK_EQ(feed.next_seq(), 1001);
    CHECK_EQ(text(feed.stats()), "delivered 5, duplicates 0, too_far 1, malformed 0, lost 995");
}

TEST("no second gap when the held packets lead up to the new one") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.on_packet(packet(256));
    feed.on_packet(packet(257));  // 256 ahead, and next after the held one
    CHECK_EQ(r.log, (Log{"gap", line_of(256), line_of(257)}));
    CHECK_EQ(feed.next_seq(), 258);
    CHECK_EQ(text(feed.stats()), "delivered 2, duplicates 0, too_far 1, malformed 0, lost 255");
}

TEST("starting late") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    for (std::uint64_t s : {1'000'000, 1'000'001, 1'000'003, 1'000'002}) feed.on_packet(packet(s));
    CHECK_EQ(r.log, (Log{"gap", line_of(1'000'000), line_of(1'000'001), line_of(1'000'002), line_of(1'000'003)}));
    CHECK_EQ(text(feed.stats()), "delivered 4, duplicates 0, too_far 1, malformed 0, lost 999999");
}

TEST("a held packet is a copy, and the first one is kept") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    auto buffer = std::make_unique<Bytes>(packet(2));
    feed.on_packet(*buffer);
    std::fill(buffer->begin(), buffer->end(), std::byte{0xFF});
    buffer.reset();
    feed.on_packet(PacketWriter(2).add(Delete{9, 9, 9}).bytes());
    CHECK_EQ(feed.stats().duplicates, 1);
    feed.on_packet(packet(1));
    CHECK_EQ(r.log, (Log{line_of(1), line_of(2)}));
    CHECK(!feed.waiting());
}

TEST("each gap needs its own call to give_up") {
    Recorder r;
    FeedHandler<Recorder> feed(r);
    feed.give_up();
    CHECK_EQ(r.log, Log{});
    for (std::uint64_t s : {3, 4, 8}) feed.on_packet(packet(s));
    feed.give_up();
    CHECK_EQ(r.log, (Log{"gap", line_of(3), line_of(4)}));
    CHECK(feed.waiting());
    CHECK_EQ(feed.next_seq(), 5);
    CHECK_EQ(feed.stats().lost, 2);
    feed.on_packet(packet(1));  // too late
    CHECK_EQ(feed.stats().duplicates, 1);
    feed.give_up();
    CHECK_EQ(feed.next_seq(), 9);
    CHECK_EQ(feed.stats().lost, 5);
    CHECK(!feed.waiting());
    feed.give_up();
    CHECK_EQ(r.log, (Log{"gap", line_of(3), line_of(4), "gap", line_of(8)}));
}

TEST("on_packet and give_up never allocate") {
    std::vector<Bytes> packets;
    for (std::uint64_t s = 1; s <= 3000; ++s) packets.push_back(packet(s));
    Counter c;
    FeedHandler<Counter> feed(c);
    const auto before = jh::alloc_count();
    for (std::size_t i = 0; i + 200 <= packets.size(); i += 200) {
        for (std::size_t k = 200; k-- > 1;) feed.on_packet(packets[i + k]);
        if (i % 400 == 0) feed.give_up(); else feed.on_packet(packets[i]);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(feed.next_seq(), 3001);
    CHECK_EQ(c.gaps, 8);
}

TEST("random arrivals match a simple model") {
    std::mt19937 rng(1);
    for (int round = 0; round < 20; ++round) {
        Recorder r;
        FeedHandler<Recorder> feed(r);
        std::set<std::uint64_t> held;
        FeedStats want;
        Log log;
        std::uint64_t next = 1;
        const auto deliver = [&] { log.push_back(line_of(next++)), ++want.delivered; };
        const auto release = [&] { while (held.erase(next)) deliver(); };
        const auto skip = [&](std::uint64_t to) { want.lost += to - next, next = to, log.push_back("gap"); };
        const int reach = round % 2 ? 12 : 400;
        for (int i = 0; i < 1500; ++i) {
            if (rng() % 50 == 0) {
                feed.give_up();
                if (!held.empty()) skip(*held.begin()), release();
            } else {
                const std::uint64_t back = std::min<std::uint64_t>(next, 5);
                const std::uint64_t seq = rng() % 3 == 0 ? next : next - back + rng() % static_cast<unsigned>(reach);
                feed.on_packet(packet(seq));
                if (seq < next || held.contains(seq)) ++want.duplicates;
                else {
                    if (seq >= next + 256) {
                        ++want.too_far;
                        while (!held.empty()) skip(*held.begin()), release();
                        if (next != seq) skip(seq);
                    }
                    held.insert(seq), release();
                }
            }
            CHECK_EQ(feed.next_seq(), next);
            CHECK_EQ(feed.waiting(), !held.empty());
            CHECK_EQ(text(feed.stats()), text(want));
        }
        CHECK_EQ(r.log.size(), log.size());
        for (std::size_t i = 0; i < log.size(); ++i) CHECK_EQ(r.log[i], log[i]);
    }
}

// Whether a packet is well formed, worked out by taking bytes off the front.
static bool well_formed(Bytes b) {
    if (b.size() > 1400) return false;
    bool ok = true;
    const auto take = [&](std::size_t n) {
        std::uint64_t v = 0;
        if (b.size() < n) return ok = false, v;
        for (std::size_t i = 0; i < n; ++i) v = v * 256 + static_cast<std::uint64_t>(b[i]);
        b.erase(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(n));
        return v;
    };
    static const std::map<char, std::size_t> shortest{{'A', 32}, {'E', 23}, {'X', 23}, {'D', 19}, {'R', 11}, {'F', 11}};
    take(8);
    for (std::uint64_t n = take(2); ok && n > 0; --n) {
        const std::uint64_t length = take(2);
        if (!ok || length == 0 || b.size() < length) return false;
        const char type = static_cast<char>(b[0]);
        if (shortest.contains(type) && length < shortest.at(type)) return false;
        if (type == 'A' && b[19] != std::byte{'B'} && b[19] != std::byte{'S'}) return false;
        b.erase(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(length));
    }
    return ok && b.empty();
}

TEST("damaged packets never cause a read out of bounds") {
    std::mt19937 rng(2);
    Counter c;
    FeedHandler<Counter> feed(c);
    std::uint64_t bad = 0, good = 0;
    for (int i = 0; i < 30'000; ++i) {
        PacketWriter w(feed.next_seq());
        for (unsigned n = rng() % 4; n > 0; --n) {
            if (rng() % 2) w.add(AddOrder{1, 2, 3, Side::sell, 4, 5}); else w.add(RefreshBegin{1, 2});
        }
        Bytes b = w.bytes();
        if (rng() % 3 == 0) b.resize(rng() % (b.size() + 1));
        for (unsigned n = rng() % 3; n > 0 && b.size() > 8; --n) b[8 + rng() % (b.size() - 8)] = static_cast<std::byte>(rng() % 4 ? rng() % 40 : rng());
        b.shrink_to_fit();
        if (well_formed(b)) ++good; else ++bad;
        feed.on_packet(b);
        CHECK_EQ(feed.stats().malformed, bad);
        CHECK_EQ(feed.stats().delivered, good);
    }
    CHECK(good > 1000 && bad > 1000);
}

TEST("two lossy lines from the simulated exchange") {
    std::mt19937 rng(3);
    SimExchange exchange(4, 3);
    Recorder perfect, r;
    FeedHandler<Recorder> all(perfect), feed(r);
    std::deque<Bytes> late;
    std::uint64_t sent = 0, dropped = 0;
    for (; sent < 5000; ++sent) {
        const Bytes p = exchange.next_packet(sent);
        const bool lost_by_a = rng() % 20 == 0, lost_by_b = rng() % 20 == 0 && !lost_by_a;
        all.on_packet(p);
        if (!lost_by_a) feed.on_packet(p);
        dropped += lost_by_a + lost_by_b;
        late.push_back(lost_by_b ? Bytes{} : p);
        while (late.size() > rng() % 30) {  // line B runs behind line A
            if (!late.front().empty()) feed.on_packet(late.front());
            late.pop_front();
        }
    }
    for (const Bytes& p : late) if (!p.empty()) feed.on_packet(p);
    CHECK_EQ(feed.next_seq(), sent + 1);
    CHECK_EQ(r.log.size(), perfect.log.size());
    for (std::size_t i = 0; i < r.log.size(); ++i) CHECK_EQ(r.log[i], perfect.log[i]);
    CHECK_EQ(text(feed.stats()), "delivered 5000, duplicates " + std::to_string(sent - dropped) + ", too_far 0, malformed 0, lost 0");
}
