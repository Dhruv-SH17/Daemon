#include "solution.hpp"
#include "harness.hpp"
#include <cstddef>
#include <memory>

#define END_OF(member) (offsetof(Instrument, member) + sizeof(Instrument::member))

SAMPLE("the hot members are in the first 64 bytes") {
    CHECK(END_OF(halted) <= 64);
    CHECK(END_OF(tick_size) <= 64);
    CHECK(END_OF(bid) <= 64);
    CHECK(END_OF(bid_qty) <= 64);
    CHECK(END_OF(ask) <= 64);
    CHECK(END_OF(ask_qty) <= 64);
    CHECK(END_OF(last_seq) <= 64);
    CHECK(END_OF(id) <= 64);
}

SAMPLE("the object starts on a line") {
    CHECK_EQ(alignof(Instrument), 64u);
    CHECK_EQ(sizeof(Instrument), 128u);
}

TEST("the members keep their types") {
    CHECK((std::is_same_v<decltype(Instrument::halted), bool>));
    CHECK((std::is_same_v<decltype(Instrument::tick_size), double>));
    CHECK((std::is_same_v<decltype(Instrument::symbol), char[24]>));
    CHECK((std::is_same_v<decltype(Instrument::bid), std::int64_t>));
    CHECK((std::is_same_v<decltype(Instrument::bid_qty), std::int32_t>));
    CHECK((std::is_same_v<decltype(Instrument::currency), char[4]>));
    CHECK((std::is_same_v<decltype(Instrument::ask), std::int64_t>));
    CHECK((std::is_same_v<decltype(Instrument::ask_qty), std::int32_t>));
    CHECK((std::is_same_v<decltype(Instrument::prev_volume), std::uint64_t>));
    CHECK((std::is_same_v<decltype(Instrument::last_seq), std::uint64_t>));
    CHECK((std::is_same_v<decltype(Instrument::limit_up), double>));
    CHECK((std::is_same_v<decltype(Instrument::id), std::uint32_t>));
    CHECK((std::is_same_v<decltype(Instrument::limit_down), double>));
}

TEST("true for arrays and the heap too") {
    std::vector<Instrument> many(5);
    for (const Instrument& i : many) {
        const auto line = [](const void* p) { return reinterpret_cast<std::uintptr_t>(p) / 64; };
        CHECK_EQ(line(&i.bid), line(&i.ask));
        CHECK_EQ(line(&i.bid), line(&i.halted));
        CHECK_EQ(line(&i.bid), line(&i.last_seq));
        CHECK_EQ(line(&i.bid), line(&i.tick_size));
    }
    const auto one = std::make_unique<Instrument>();
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(one.get()) % 64, 0u);
}
