#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <string>
#include <vector>

using Bytes = std::vector<std::uint8_t>;

const char* name_of(ParseStatus s) {
    switch (s) {
        case ParseStatus::complete: return "complete";
        case ParseStatus::need_more: return "need_more";
        case ParseStatus::bad_length: return "bad_length";
        case ParseStatus::bad_field: return "bad_field";
    }
    return "an invalid status";
}

std::string text(const ParseResult& r) {
    return std::string(name_of(r.status)) + " consumed=" + std::to_string(r.consumed) + " handled=" +
           std::to_string(r.handled) + " unknown=" + std::to_string(r.unknown);
}

struct Log {
    std::vector<std::string> lines;
    static std::string n(std::uint64_t v) { return " " + std::to_string(v); }
    void on(const AddOrder& m) {
        lines.push_back("A" + n(m.time) + n(m.id) + " " + m.side + n(m.qty) + " [" + std::string(m.symbol) + "]" + n(m.price));
    }
    void on(const Execute& m) { lines.push_back("E" + n(m.time) + n(m.id) + n(m.qty)); }
    void on(const Cancel& m) { lines.push_back("X" + n(m.time) + n(m.id) + n(m.qty)); }
    void on(const Delete& m) { lines.push_back("D" + n(m.time) + n(m.id)); }
};

// Copies into an exactly sized heap block, so AddressSanitizer sees any read past either end.
struct Exact {
    std::unique_ptr<std::byte[]> data;
    std::size_t size;
    explicit Exact(const Bytes& b) : data(new std::byte[b.size()]), size(b.size()) {
        for (std::size_t i = 0; i < size; ++i) data[i] = std::byte{b[i]};
    }
    std::span<const std::byte> span() const { return {data.get(), size}; }
};

ParseResult run(const Bytes& b, Log& log) {
    Exact e(b);
    return parse(e.span(), log);
}

void put(Bytes& b, std::uint64_t v, int n) {
    for (int i = n - 1; i >= 0; --i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
void frame(Bytes& out, const Bytes& body) {
    put(out, body.size(), 2);
    out.insert(out.end(), body.begin(), body.end());
}
Bytes first(const Bytes& b, std::size_t n) { return Bytes(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(n)); }
Bytes add_body(std::uint64_t time, std::uint64_t id, char side, std::uint32_t qty, std::string sym, std::uint32_t price) {
    Bytes b{'A'};
    put(b, time, 6);
    put(b, id, 8);
    b.push_back(static_cast<std::uint8_t>(side));
    put(b, qty, 4);
    sym.resize(8, ' ');
    b.insert(b.end(), sym.begin(), sym.end());
    put(b, price, 4);
    return b;
}
Bytes qty_body(char type, std::uint64_t time, std::uint64_t id, std::uint32_t qty) {
    Bytes b{static_cast<std::uint8_t>(type)};
    put(b, time, 6);
    put(b, id, 8);
    put(b, qty, 4);
    return b;
}
Bytes delete_body(std::uint64_t time, std::uint64_t id) {
    Bytes b{'D'};
    put(b, time, 6);
    put(b, id, 8);
    return b;
}

SAMPLE("the example from the description") {
    Log log;
    const Bytes b{0x00, 0x0F, 0x44, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0x2A,
                  0x00, 0x03, 0x5A, 1, 2,
                  0x00, 0x13, 0x58, 0};
    CHECK_EQ(text(run(b, log)), "need_more consumed=22 handled=1 unknown=1");
    CHECK_EQ(log.lines, (std::vector<std::string>{"D 5 42"}));
}

SAMPLE("one message of each type") {
    Log log;
    Bytes b;
    frame(b, add_body(1, 100, 'B', 500, "AAPL", 1'900'000));
    frame(b, qty_body('E', 2, 100, 200));
    frame(b, qty_body('X', 3, 100, 100));
    frame(b, delete_body(4, 100));
    CHECK_EQ(text(run(b, log)), "complete consumed=93 handled=4 unknown=0");
    CHECK_EQ(log.lines, (std::vector<std::string>{"A 1 100 B 500 [AAPL] 1900000", "E 2 100 200", "X 3 100 100", "D 4 100"}));
}

SAMPLE("a zero length is an error") {
    Log log;
    CHECK_EQ(text(run({0, 0}, log)), "bad_length consumed=0 handled=0 unknown=0");
}

TEST("an empty buffer is complete") {
    Log log;
    CHECK_EQ(text(parse(std::span<const std::byte>{}, log)), "complete consumed=0 handled=0 unknown=0");
}

TEST("the largest field values are read correctly") {
    Log log;
    Bytes b;
    frame(b, add_body(0xFFFFFFFFFFFF, ~0ull, 'S', ~0u, "ZZZZZZZZ", ~0u));
    frame(b, qty_body('E', 0x8091A2B3C4D5, 0x8182838485868788, 0x80FF7F01));
    CHECK_EQ(text(run(b, log)), "complete consumed=55 handled=2 unknown=0");
    CHECK_EQ(log.lines, (std::vector<std::string>{
        "A 281474976710655 18446744073709551615 S 4294967295 [ZZZZZZZZ] 4294967295",
        "E " + std::to_string(0x8091A2B3C4D5) + " " + std::to_string(0x8182838485868788) + " " + std::to_string(0x80FF7F01)}));
}

TEST("only trailing spaces are removed from a symbol") {
    Log log;
    Bytes b;
    std::vector<std::string> want;
    for (const char* s : {"", "A", " A", "BRK B", "ABCDEFGH", "ABCDEFG"}) {
        frame(b, add_body(0, 0, 'B', 0, s, 0));
        want.push_back(std::string("A 0 0 B 0 [") + s + "] 0");
    }
    CHECK_EQ(run(b, log).handled, 6);
    CHECK_EQ(log.lines, want);
}

TEST("the symbol is a view into the buffer") {
    struct H {
        const char* seen = nullptr;
        void on(const AddOrder& m) { seen = m.symbol.data(); }
        void on(const Execute&) {}
        void on(const Cancel&) {}
        void on(const Delete&) {}
    } h;
    Bytes b;
    frame(b, add_body(1, 2, 'B', 3, "MSFT", 4));
    Exact e(b);
    parse(e.span(), h);
    CHECK_MSG(h.seen == reinterpret_cast<const char*>(e.data.get() + 22), "symbol doesn't point into the input buffer");
}

TEST("every truncation point asks for more") {
    Bytes whole;
    std::vector<std::size_t> ends{0};
    for (const Bytes& body : {add_body(1, 2, 'S', 3, "VOD", 4), Bytes{'?', 1, 2, 3}, delete_body(5, 6), qty_body('X', 7, 8, 9)}) {
        frame(whole, body);
        ends.push_back(whole.size());
    }
    for (std::size_t cut = 0; cut <= whole.size(); ++cut) {
        Log log;
        const auto r = run(first(whole, cut), log);
        const auto done = static_cast<std::size_t>(std::upper_bound(ends.begin(), ends.end(), cut) - ends.begin()) - 1;
        const std::size_t unknown = done >= 2;
        const ParseResult want{ends[done] == cut ? ParseStatus::complete : ParseStatus::need_more, ends[done], done - unknown, unknown};
        CHECK_EQ("cut at " + std::to_string(cut) + ": " + text(r), "cut at " + std::to_string(cut) + ": " + text(want));
    }
}

TEST("a length too short for its type is an error") {
    for (const Bytes& body : {add_body(1, 2, 'B', 3, "A", 4), qty_body('E', 1, 2, 3), qty_body('X', 1, 2, 3), delete_body(1, 2)}) {
        for (std::size_t n = 1; n < body.size(); ++n) {
            Log log;
            Bytes b;
            frame(b, delete_body(9, 9));
            frame(b, first(body, n));
            CHECK_EQ(text(run(b, log)), "bad_length consumed=17 handled=1 unknown=0");
            // The same with valid data after it: the parser must not borrow from the next message.
            frame(b, delete_body(8, 8));
            CHECK_EQ(text(run(b, log)), "bad_length consumed=17 handled=1 unknown=0");
        }
    }
}

TEST("extra bytes at the end of a known body are ignored") {
    Log log;
    Bytes b;
    Bytes body = delete_body(1, 2);
    body.resize(18, 0xAA);
    frame(b, body);
    body = add_body(3, 4, 'B', 5, "X", 6);
    body.resize(300, 0xEE);
    frame(b, body);
    frame(b, delete_body(7, 8));
    CHECK_EQ(text(run(b, log)), "complete consumed=339 handled=3 unknown=0");
    CHECK_EQ(log.lines, (std::vector<std::string>{"D 1 2", "A 3 4 B 5 [X] 6", "D 7 8"}));
}

TEST("a bad side stops the parse, without calling the handler") {
    for (char side : {'b', ' ', '\0', '\xC2'}) {
        Log log;
        Bytes b;
        frame(b, delete_body(1, 2));
        frame(b, add_body(3, 4, side, 5, "X", 6));
        frame(b, delete_body(7, 8));
        CHECK_EQ(text(run(b, log)), "bad_field consumed=17 handled=1 unknown=0");
        CHECK_EQ(log.lines, (std::vector<std::string>{"D 1 2"}));
    }
}

TEST("an incomplete body is need_more, even if it already looks wrong") {
    Log log;
    const std::string want = "need_more consumed=0 handled=0 unknown=0";
    CHECK_EQ(text(run({0x00}, log)), want);
    CHECK_EQ(text(run({0x00, 0x05}, log)), want);
    CHECK_EQ(text(run({0x00, 0x05, 'A', 1}, log)), want);  // too short for an 'A'
    CHECK_EQ(text(run({0x00, 0x05, '?'}, log)), want);     // unknown type
    CHECK_EQ(text(run({0xFF, 0xFF, 'D'}, log)), want);
    Bytes b;
    frame(b, add_body(1, 2, '?', 3, "A", 4));  // bad side
    b.pop_back();
    CHECK_EQ(text(run(b, log)), want);
}

TEST("unknown types of any length are skipped") {
    Log log;
    Bytes b;
    frame(b, {0xFF});
    frame(b, Bytes(65535, 'z'));
    frame(b, {'a', 0, 0});
    frame(b, delete_body(1, 2));
    CHECK_EQ(text(run(b, log)), "complete consumed=65562 handled=1 unknown=3");
}

TEST("parsing never allocates") {
    struct H {
        std::uint64_t sum = 0;
        void on(const AddOrder& m) { sum += m.symbol.size(); }
        void on(const Execute& m) { sum += m.id; }
        void on(const Cancel& m) { sum += m.id; }
        void on(const Delete& m) { sum += m.id; }
    } h;
    Bytes b;
    for (int i = 0; i < 100; ++i) {
        frame(b, add_body(1, 2, 'B', 3, "ABCDEFGH", 4));
        frame(b, qty_body('E', 1, 1, 1));
    }
    Exact e(b);
    const auto before = jh::alloc_count();
    const auto r = parse(e.span(), h);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(r.handled, 200);
    CHECK_EQ(h.sum, 900);
}

// A deliberately plain model of the rules, reading through a bounds-checked at().
ParseResult model(const Bytes& b, Log& log) {
    std::size_t pos = 0, handled = 0, unknown = 0;
    const auto num = [&](std::size_t at, std::size_t n) {
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < n; ++i) v = v * 256 + b.at(at + i);
        return v;
    };
    const auto num32 = [&](std::size_t at) { return static_cast<std::uint32_t>(num(at, 4)); };
    const auto stop = [&](ParseStatus s) { return ParseResult{s, pos, handled, unknown}; };
    for (;;) {
        if (pos == b.size()) return stop(ParseStatus::complete);
        if (pos + 1 == b.size()) return stop(ParseStatus::need_more);
        const auto len = num(pos, 2);
        if (len == 0) return stop(ParseStatus::bad_length);
        if (pos + 2 + len > b.size()) return stop(ParseStatus::need_more);
        const std::size_t at = pos + 2;
        const char type = static_cast<char>(b[at]);
        const std::size_t need = type == 'A' ? 32 : type == 'E' || type == 'X' ? 19 : type == 'D' ? 15 : 0;
        if (need == 0) {
            ++unknown;
            pos = at + len;
            continue;
        }
        if (len < need) return stop(ParseStatus::bad_length);
        const auto time = num(at + 1, 6), id = num(at + 7, 8);
        if (type == 'A') {
            const char side = static_cast<char>(b[at + 15]);
            if (side != 'B' && side != 'S') return stop(ParseStatus::bad_field);
            std::string sym;
            for (std::size_t i = 0; i < 8; ++i) sym += static_cast<char>(b[at + 20 + i]);
            while (!sym.empty() && sym.back() == ' ') sym.pop_back();
            log.on(AddOrder{time, id, side, num32(at + 16), sym, num32(at + 28)});
        } else if (type == 'E') {
            log.on(Execute{time, id, num32(at + 15)});
        } else if (type == 'X') {
            log.on(Cancel{time, id, num32(at + 15)});
        } else {
            log.on(Delete{time, id});
        }
        ++handled;
        pos = at + len;
    }
}

Bytes random_stream(std::mt19937_64& rng, int messages) {
    const auto u32 = [&] { return static_cast<std::uint32_t>(rng()); };
    Bytes b;
    for (int i = 0; i < messages; ++i) {
        Bytes body;
        switch (rng() % 5) {
            case 0: body = add_body(rng(), rng(), rng() % 2 ? 'B' : 'S', u32(), std::string(rng() % 9, 'Q'), u32()); break;
            case 1: body = qty_body('E', rng(), rng(), u32()); break;
            case 2: body = qty_body('X', rng(), rng(), u32()); break;
            case 3: body = delete_body(rng(), rng()); break;
            default: body.assign(1 + rng() % 40, static_cast<std::uint8_t>('a' + rng() % 26));
        }
        if (rng() % 8 == 0) body.resize(body.size() + rng() % 5, 0);
        frame(b, body);
    }
    return b;
}

TEST("randomised: corrupted streams match a simple model") {
    std::mt19937_64 rng(2024);
    for (int round = 0; round < 4000; ++round) {
        Bytes b = random_stream(rng, 1 + static_cast<int>(rng() % 8));
        for (auto flips = rng() % 4; flips > 0; --flips) {
            const auto value = rng() % 3 ? rng() % 40 : rng() % 256;
            b[rng() % b.size()] = static_cast<std::uint8_t>(value);
        }
        if (rng() % 3 == 0) b.resize(rng() % (b.size() + 1));
        Log got, want;
        const auto r = run(b, got), m = model(b, want);
        CHECK_EQ(text(r), text(m));
        CHECK_EQ(got.lines, want.lines);
    }
}

TEST("randomised: a stream split into arbitrary reads gives the same messages") {
    std::mt19937_64 rng(7);
    for (int round = 0; round < 200; ++round) {
        const Bytes b = random_stream(rng, 40);
        Log want, got;
        model(b, want);
        Bytes pending;
        for (std::size_t at = 0; at < b.size();) {
            const std::size_t n = std::min<std::size_t>(1 + rng() % 50, b.size() - at);
            for (std::size_t i = 0; i < n; ++i) pending.push_back(b[at++]);
            const auto r = run(pending, got);
            CHECK(r.consumed <= pending.size());
            CHECK_EQ(name_of(r.status), std::string(r.consumed == pending.size() ? "complete" : "need_more"));
            pending.erase(pending.begin(), pending.begin() + static_cast<std::ptrdiff_t>(r.consumed));
        }
        CHECK_EQ(pending.size(), 0);
        CHECK_EQ(got.lines, want.lines);
    }
}
