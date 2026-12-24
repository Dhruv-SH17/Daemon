#include "solution.hpp"
#include "harness.hpp"
#include <memory>

using Bytes = std::vector<std::byte>;
template <class T> static void put(Bytes& b, T v) {
    for (std::size_t i = 0; i < sizeof(T); ++i) b.push_back(static_cast<std::byte>(static_cast<std::uint64_t>(v) >> (8 * i)));
}
static Bytes header(std::uint16_t length, std::uint16_t id = 7, std::uint16_t version = 0) {
    Bytes b;
    put(b, length); put(b, id); put(b, std::uint16_t{1}); put(b, version);
    return b;
}
static Bytes trade(std::uint16_t length, std::uint16_t version = 0) {
    Bytes b = header(length, 7, version);
    put(b, std::int64_t{-1000}); put(b, std::uint32_t{10}); put(b, 'S'); put(b, std::uint64_t{0x1122334455667788});
    b.resize(8u + length, std::byte{0xEE});
    return b;
}
// Decodes from exactly sized heap memory, at an odd address.
static Decoded run(const Bytes& b) {
    auto p = std::make_unique<std::byte[]>(b.size() + 1);
    std::copy(b.begin(), b.end(), p.get() + 1);
    return decode({p.get() + 1, b.size()});
}

SAMPLE("the example: version 0") {
    Bytes b = header(12);
    put(b, std::int64_t{1000}); put(b, std::uint32_t{10});
    const Decoded d = run(b);
    CHECK_EQ(d.status, Status::trade);
    CHECK_EQ(d.consumed, 20);
    CHECK_EQ(d.trade.price, 1000);
    CHECK_EQ(d.trade.qty, 10u);
    CHECK_EQ(d.trade.aggressor, '?');
    CHECK_EQ(d.trade.match_id, 0);
}

SAMPLE("version 2 has every field") {
    const Decoded d = run(trade(21, 2));
    CHECK_EQ(d.status, Status::trade);
    CHECK_EQ(d.consumed, 29);
    CHECK_EQ(d.trade.price, -1000);
    CHECK_EQ(d.trade.aggressor, 'S');
    CHECK_EQ(d.trade.match_id, 0x1122334455667788);
}

TEST("a future version with extra bytes") {
    const Decoded d = run(trade(40, 9));
    CHECK_EQ(d.status, Status::trade);
    CHECK_EQ(d.consumed, 48);
    CHECK_EQ(d.trade.match_id, 0x1122334455667788);
}

TEST("every body length from too short to complete") {
    for (std::uint16_t n = 0; n <= 25; ++n) {
        const Decoded d = run(trade(n));
        if (n < 12) {
            CHECK_EQ(d.status, Status::bad);
            CHECK_EQ(d.consumed, 0);
            CHECK_EQ(d.trade.price, 0);
            continue;
        }
        CHECK_EQ(d.status, Status::trade);
        CHECK_EQ(d.consumed, n + 8);
        CHECK_EQ(d.trade.qty, 10u);
        CHECK_EQ(d.trade.aggressor, n >= 13 ? 'S' : '?');
        CHECK_EQ(d.trade.match_id, n >= 21 ? 0x1122334455667788ull : 0ull);
    }
}

TEST("the next message's bytes are never read as missing fields") {
    Bytes b = trade(12);
    const Bytes second = trade(21);
    b.insert(b.end(), second.begin(), second.end());
    const Decoded d = run(b);
    CHECK_EQ(d.consumed, 20);
    CHECK_EQ(d.trade.aggressor, '?');
    CHECK_EQ(d.trade.match_id, 0);
}

TEST("incomplete input and other types") {
    const Bytes whole = trade(21);
    for (std::size_t n = 0; n < whole.size(); ++n) {
        const Decoded d = run(Bytes(whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(n)));
        CHECK_EQ(d.status, Status::need_more);
        CHECK_EQ(d.consumed, 0);
    }
    Bytes other = header(3, 9);
    CHECK_EQ(run(other).status, Status::need_more);
    other.resize(11);
    CHECK_EQ(run(other).status, Status::other);
    CHECK_EQ(run(other).consumed, 11);
    CHECK_EQ(run(header(0, 5)).status, Status::other);
    CHECK_EQ(run(header(0, 5)).consumed, 8);
}
