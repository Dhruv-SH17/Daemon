#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

namespace {
// The baseline, and the reference for correctness: one byte at a time.
__attribute__((noinline, noclone)) std::optional<std::size_t> scalar(std::string_view msg, std::span<FixField> out) {
    std::size_t count = 0, i = 0;
    while (i < msg.size()) {
        const std::size_t start = i;
        std::uint32_t tag = 0;
        while (i < msg.size() && msg[i] != '=') {
            const auto d = static_cast<unsigned>(msg[i] - '0');
            if (d > 9 || (i == start && d == 0) || i - start == 9) return std::nullopt;
            tag = tag * 10 + d;
            ++i;
        }
        if (i == msg.size() || i == start) return std::nullopt;
        const std::size_t value = ++i;
        while (i < msg.size() && msg[i] != '\x01') ++i;
        if (i == msg.size() || i == value || count == out.size()) return std::nullopt;
        out[count++] = {tag, static_cast<std::uint32_t>(value), static_cast<std::uint32_t>(i - value)};
        ++i;
    }
    return count;
}

__attribute__((noinline, noclone)) std::optional<std::size_t> yours(std::string_view msg, std::span<FixField> out) {
    return index_fields(msg, out);
}

// Messages below are written with | for SOH, to keep them readable.
std::string fix(std::string s) {
    for (char& c : s) if (c == '|') c = '\x01';
    return s;
}
std::string readable(std::string s) {
    for (char& c : s) if (c == '\x01') c = '|';
    return s;
}

// Runs index_fields on a heap copy of exactly the right size, so AddressSanitizer catches a read outside it.
std::optional<std::vector<FixField>> run(const std::string& msg, std::size_t max_fields = 400) {
    const auto copy = std::make_unique<char[]>(msg.size());
    std::copy(msg.begin(), msg.end(), copy.get());
    std::vector<FixField> out(max_fields);
    const auto n = index_fields({copy.get(), msg.size()}, out);
    if (!n) return std::nullopt;
    CHECK(*n <= max_fields);
    out.resize(*n);
    return out;
}

void check_same(const std::string& msg) {
    std::vector<FixField> want(400);
    const auto n = scalar(msg, want);
    const auto got = run(msg);
    const std::string where = " for \"" + readable(msg) + "\"";
    CHECK_MSG(got.has_value() == n.has_value(), (n ? "expected fields, got nullopt" : "expected nullopt, got fields") + where);
    if (!n) return;
    CHECK_MSG(got->size() == *n, "expected " + std::to_string(*n) + " fields, got " + std::to_string(got->size()) + where);
    auto text = [](const FixField& f) {
        return "tag " + std::to_string(f.tag) + ", pos " + std::to_string(f.value_pos) + ", len " + std::to_string(f.value_len);
    };
    for (std::size_t i = 0; i < *n; ++i) {
        const std::string g = text((*got)[i]), w = text(want[i]);
        CHECK_MSG(g == w, "field " + std::to_string(i) + ": expected " + w + "; got " + g + where);
    }
}

void check_rejected(const std::string& msg) {
    CHECK_MSG(!run(fix(msg)).has_value(), "expected nullopt, got fields for \"" + msg + "\"");
}
}  // namespace

SAMPLE("indexes the fields of a short message") {
    const std::string msg = fix("8=FIX.4.4|35=D|55=VOD.L|38=100|");
    const auto f = run(msg);
    CHECK_MSG(f.has_value(), "returned nullopt for a valid message");
    CHECK_EQ(f->size(), 4);
    CHECK_EQ((*f)[0].tag, 8);
    CHECK_EQ(msg.substr((*f)[0].value_pos, (*f)[0].value_len), "FIX.4.4");
    CHECK_EQ((*f)[2].tag, 55);
    CHECK_EQ((*f)[2].value_pos, 18);
    CHECK_EQ((*f)[2].value_len, 5);
    CHECK_EQ(msg.substr((*f)[3].value_pos, (*f)[3].value_len), "100");
}

SAMPLE("only the first '=' of a field is a delimiter") {
    const std::string msg = fix("58=a=b=|10=128|");
    const auto f = run(msg);
    CHECK_MSG(f.has_value(), "returned nullopt for a valid message");
    CHECK_EQ(f->size(), 2);
    CHECK_EQ((*f)[0].tag, 58);
    CHECK_EQ(msg.substr((*f)[0].value_pos, (*f)[0].value_len), "a=b=");
    CHECK_EQ((*f)[1].tag, 10);
}

SAMPLE("malformed messages are rejected") {
    check_rejected("35=D|55=VOD.L");
    check_rejected("35=D|55|10=1|");
    check_rejected("35=|");
    check_rejected("3x=D|");
}

TEST("an empty message has no fields") {
    const auto n = index_fields({}, {});
    CHECK(n.has_value());
    CHECK_EQ(*n, 0);
}

TEST("tag rules") {
    for (const char* s : {"1=a|", "999999999=a|", "10=a|"}) check_same(fix(s));
    for (const char* s : {"=a|", "0=a|", "012=a|", "1234567890=a|", "-1=a|", "+1=a|", " 1=a|", "1 =a|", "|", "||", "1=a||",
                          "|1=a|", "=|", "="})
        check_rejected(s);
}

TEST("the output can be exactly full, but not overflow") {
    const std::string msg = fix("1=a|2=b|3=c|");
    const auto f = run(msg, 3);
    CHECK_MSG(f.has_value(), "returned nullopt although the fields fit exactly");
    CHECK_EQ(f->size(), 3);
    CHECK(!run(msg, 2).has_value());
    CHECK(!run(msg, 0).has_value());
}

TEST("a field of any length, starting at any offset") {
    for (std::size_t lead = 1; lead <= 70; ++lead)
        for (std::size_t len = 1; len <= 140; len += lead % 3 + 1)
            check_same(fix("1=" + std::string(lead, 'x') + "|448=" + std::string(len, '=') + "|10=7|"));
}

TEST("a value longer than several blocks") {
    check_same(fix("58=" + std::string(1000, 'x') + "|10=1|"));
    check_same(fix("58=" + std::string(1000, '=') + "|10=1|"));
    check_same("58=" + std::string(1000, 'x'));
    check_same(std::string(1000, '7'));
}

TEST("bytes above 127 are ordinary value bytes") {
    std::string value;
    for (int c = 2; c < 256; ++c) value += static_cast<char>(c);
    check_same("58=" + value + fix("|10=1|"));
}

TEST("every prefix of a message") {
    const std::string msg = fix("8=FIX.4.4|9=178|35=8|49=EXCH|56=CLIENT|34=2|52=20240102-09:30:00.123|37=ORD0001|11=C1|17=E1|150=F|"
                                "39=2|55=VOD.L|54=1|38=100|44=72.5|32=100|31=72.5|151=0|14=100|6=72.5|58=k=v|10=128|");
    for (std::size_t n = 0; n <= msg.size(); ++n) check_same(msg.substr(0, n));
}

TEST("random messages match a byte-by-byte parser") {
    std::mt19937 rng(40);
    for (int i = 0; i < 20'000; ++i) {
        std::string msg;
        const int fields = static_cast<int>(rng() % 20);
        for (int f = 0; f < fields; ++f) {
            msg += std::to_string(rng() % 3 ? rng() % 200 + 1 : rng() % 999'999 + 1) + '=';
            for (int n = static_cast<int>(rng() % (rng() % 8 ? 12 : 90)) + 1; n > 0; --n) msg += "ab=0.7:\xff"[rng() % 8];
            msg += '\x01';
        }
        if (!msg.empty() && rng() % 2) msg[rng() % msg.size()] = "\x01=05a"[rng() % 5];  // often makes it malformed
        check_same(msg);
    }
}

PERF_TEST("execution reports, against a byte-by-byte parser") {
    std::mt19937 rng(41);
    // Value lengths vary from message to message, as they do in a real session.
    auto text = [&](std::size_t min, std::size_t max) {
        std::string s;
        for (std::size_t n = min + rng() % (max - min + 1); n > 0; --n) s += "0123456789ABCDEF-"[rng() % 17];
        return s;
    };
    auto digits = [&](std::size_t min, std::size_t max) {
        std::string s = "1";
        for (std::size_t n = min + rng() % (max - min + 1); n > 1; --n) s += static_cast<char>('0' + rng() % 10);
        return s;
    };
    std::vector<std::string> msgs;
    std::size_t bytes = 0;
    for (int i = 0; i < 1000; ++i) {
        const std::string time = "20240102-09:30:00." + digits(3, 9);
        msgs.push_back(fix("8=FIX.4.4|9=" + digits(3, 3) + "|35=8|49=" + text(4, 24) + "|56=" + text(4, 24) + "|34=" + digits(1, 7) +
                           "|52=" + time + "|37=" + text(8, 32) + "|11=" + text(8, 32) + "|17=" + text(8, 32) + "|150=F|39=1|1=" +
                           text(6, 20) + "|55=" + text(3, 21) + "|54=1|38=" + digits(1, 6) + "|44=" + digits(1, 4) + "." +
                           digits(1, 4) + "|60=" + time + "|58=" + text(10, 80) + "|10=" + digits(3, 3) + "|"));
        bytes += msgs.back().size();
    }
    std::vector<FixField> out(64);
    auto time_all = [&](auto parse, std::uint64_t& sum) {
        return jh::best_ns(1, [&] {
            sum = 0;
            for (int rep = 0; rep < 10; ++rep)
                for (const std::string& m : msgs) {
                    const auto n = parse(m, out);
                    CHECK_MSG(n.has_value(), "returned nullopt for a valid message");
                    sum += out[*n - 1].value_pos + out[*n / 2].tag + *n;
                }
        }) / 10'000;
    };
    double base = 1e300, mine = 1e300;
    std::uint64_t want = 0, got = 0;
    for (int round = 0; round < 30; ++round) {  // take turns, so other load on the machine affects both
        base = std::min(base, time_all(scalar, want));
        mine = std::min(mine, time_all(yours, got));
    }
    CHECK_EQ(got, want);
    jh::metric("message size", static_cast<double>(bytes) / 1000, "bytes");
    jh::metric("byte by byte", base, "ns/message");
    jh::metric("yours", mine, "ns/message");
    jh::metric("speed-up", base / mine, "x");
    CHECK_MSG(base / mine > 1.3, "less than 1.3x as fast as the byte-by-byte parser");
}
