#include "solution.hpp"
#include "harness.hpp"
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct AddOrder {
    static constexpr std::uint8_t kType = 'A';
    std::uint64_t order_id;
    std::uint32_t quantity;
    std::int32_t price;
};
struct Cancel {
    static constexpr std::uint8_t kType = 'X';
    std::uint64_t order_id;
};
struct Heartbeat {
    static constexpr std::uint8_t kType = 0;
    std::uint8_t session;
};
struct Trade {
    static constexpr std::uint8_t kType = 255;
    double price;
    std::uint16_t venue;
};
using Messages = TypeList<AddOrder, Cancel, Heartbeat, Trade>;

template <class M>
static std::vector<std::byte> packet_of(const M& m) {
    std::vector<std::byte> p(1 + sizeof(M));
    p[0] = std::byte{M::kType};
    std::memcpy(p.data() + 1, &m, sizeof(M));
    p.shrink_to_fit();  // so that ASan catches reads past the end
    return p;
}

struct Recorder {
    std::string log;
    Recorder() = default;
    Recorder(const Recorder&) = delete;
    void operator()(const AddOrder& m) {
        log += "A" + std::to_string(m.order_id) + "," + std::to_string(m.quantity) + "," + std::to_string(m.price) + ";";
    }
    void operator()(const Cancel& m) { log += "X" + std::to_string(m.order_id) + ";"; }
    int operator()(const Heartbeat& m) { log += "H" + std::to_string(m.session) + ";"; return 1; }
    bool operator()(const Trade& m) {
        log += "T" + std::to_string(static_cast<int>(m.price * 100)) + "," + std::to_string(m.venue) + ";";
        return false;  // the return value must be ignored
    }
};

SAMPLE("contains and index_of") {
    using L = TypeList<int, char, int>;
    CHECK(contains_v<L, char>);
    CHECK(!contains_v<L, double>);
    CHECK_EQ((index_of_v<L, int>), 0);
    CHECK_EQ((index_of_v<L, char>), 1);
    CHECK_EQ((index_of_v<L, double>), npos);
}

SAMPLE("adjacent duplicates are removed") {
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<1, 1, 2, 2, 2, 1>>, ValueList<1, 2, 1>>);
}

SAMPLE("the table maps codes to positions") {
    using L = TypeList<AddOrder, Cancel>;
    CHECK_EQ(type_table<L>['A'], 0);
    CHECK_EQ(type_table<L>['X'], 1);
    CHECK_EQ(type_table<L>['Z'], kNoMessage);
}

SAMPLE("dispatch decodes a message and calls the handler") {
    Recorder r;
    CHECK((dispatch<Messages>(packet_of(Cancel{42}), r)));
    CHECK_EQ(r.log, "X42;");
    CHECK((dispatch<Messages>(packet_of(AddOrder{7, 100, -5}), r)));
    CHECK_EQ(r.log, "X42;A7,100,-5;");
}

TEST("types must match exactly") {
    using L = TypeList<const int, int&, int*, void>;
    CHECK(!contains_v<L, int>);
    CHECK_EQ((index_of_v<L, int>), npos);
    CHECK_EQ((index_of_v<L, const int>), 0);
    CHECK_EQ((index_of_v<L, int&>), 1);
    CHECK_EQ((index_of_v<L, int*>), 2);
    CHECK(contains_v<L, void>);
    CHECK_EQ((index_of_v<L, void>), 3);
}

TEST("empty lists") {
    CHECK(!contains_v<TypeList<>, int>);
    CHECK_EQ((index_of_v<TypeList<>, int>), npos);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<>>, ValueList<>>);
    for (std::uint8_t p : type_table<TypeList<>>) CHECK_EQ(p, kNoMessage);
    CHECK(!(dispatch<TypeList<>>(packet_of(Cancel{1}), [](const auto&) {})));
}

TEST("the first and last positions are found") {
    using L = TypeList<char, short, int, long, float, double>;
    CHECK_EQ((index_of_v<L, char>), 0);
    CHECK_EQ((index_of_v<L, double>), 5);
    CHECK(contains_v<L, char>);
    CHECK(contains_v<L, double>);
}

TEST("results are usable in constant expressions") {
    using L = TypeList<int, char>;
    CHECK_EQ((std::integral_constant<std::size_t, index_of_v<L, char>>::value), 1);
    CHECK_EQ((std::bool_constant<contains_v<L, char>>::value), true);
    CHECK_EQ((std::integral_constant<std::uint8_t, type_table<TypeList<AddOrder, Cancel>>['X']>::value), 1);
}

enum class Side { Buy, Sell };

TEST("adjacent duplicates: runs, singles, and other value types") {
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<5>>, ValueList<5>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<5, 5>>, ValueList<5>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<5, 5, 5, 5, 5>>, ValueList<5>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<1, 2, 3>>, ValueList<1, 2, 3>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<1, 2, 1, 2>>, ValueList<1, 2, 1, 2>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<0, 0, -1, -1, 0, 3, 3>>, ValueList<0, -1, 0, 3>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<'a', 'a', 'b'>>, ValueList<'a', 'b'>>);
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<ValueList<Side::Buy, Side::Buy, Side::Sell>>,
                         ValueList<Side::Buy, Side::Sell>>);
}

template <std::size_t... I> auto thirds(std::index_sequence<I...>) -> ValueList<(I / 3)...>;
template <std::size_t... I> auto iota(std::index_sequence<I...>) -> ValueList<I...>;

TEST("a list of 300 values") {
    using Runs = decltype(thirds(std::make_index_sequence<300>{}));
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<Runs>, decltype(iota(std::make_index_sequence<100>{}))>);
    using Distinct = decltype(iota(std::make_index_sequence<300>{}));
    CHECK(std::is_same_v<remove_adjacent_duplicates_t<Distinct>, Distinct>);
}

template <std::size_t N> struct Numbered {
    static constexpr std::uint8_t kType = static_cast<std::uint8_t>(255 - N);
    std::uint8_t value;
};
template <std::size_t... I> auto numbered(std::index_sequence<I...>) -> TypeList<Numbered<I>...>;

TEST("a list of 200 messages: every code is right") {
    using L = decltype(numbered(std::make_index_sequence<200>{}));
    for (int code = 0; code < 256; ++code) {
        const int want = code > 55 ? 255 - code : kNoMessage;
        CHECK_EQ(static_cast<int>(type_table<L>[static_cast<std::size_t>(code)]), want);
        const std::vector<std::byte> p{static_cast<std::byte>(code), std::byte{9}};
        int seen = -1;
        const bool called = dispatch<L>(p, [&]<std::size_t N>(const Numbered<N>& m) {
            CHECK_EQ(m.value, 9);
            seen = static_cast<int>(N);
        });
        CHECK_EQ(called, code > 55);
        CHECK_EQ(seen, code > 55 ? want : -1);
    }
}

TEST("codes 0 and 255 work like any other") {
    Recorder r;
    CHECK((dispatch<Messages>(packet_of(Heartbeat{9}), r)));
    CHECK((dispatch<Messages>(packet_of(Trade{1.25, 3}), r)));
    CHECK_EQ(r.log, "H9;T125,3;");
}

TEST("empty, unknown and short packets are rejected without calling the handler") {
    Recorder r;
    CHECK(!(dispatch<Messages>(std::span<const std::byte>{}, r)));
    std::vector<std::byte> unknown(64, std::byte{'?'});
    CHECK(!(dispatch<Messages>(unknown, r)));
    for (std::size_t size = 1; size < 1 + sizeof(AddOrder); ++size) {
        std::vector<std::byte> p(size);
        p[0] = std::byte{'A'};
        CHECK(!(dispatch<Messages>(p, r)));
    }
    CHECK_EQ(r.log, "");
}

TEST("extra bytes are ignored, and any alignment works") {
    for (std::size_t offset = 0; offset < 16; ++offset) {
        const auto p = packet_of(AddOrder{123456789012345, 10, 20});
        std::vector<std::byte> buffer(offset + p.size() + 5, std::byte{0xEE});
        std::memcpy(buffer.data() + offset, p.data(), p.size());
        Recorder r;
        CHECK((dispatch<Messages>(std::span<const std::byte>(buffer).subspan(offset), r)));
        CHECK_EQ(r.log, "A123456789012345,10,20;");
    }
}

TEST("the handler can be a temporary, const, or move-only") {
    int calls = 0;
    CHECK((dispatch<Messages>(packet_of(Cancel{1}), [&calls](const auto&) { ++calls; })));
    const auto handler = [&calls](const auto&) { ++calls; };
    CHECK((dispatch<Messages>(packet_of(Cancel{1}), handler)));
    CHECK((dispatch<Messages>(packet_of(Cancel{1}), [&calls, p = std::make_unique<int>(3)](const auto&) { calls += *p; })));
    CHECK_EQ(calls, 5);
}

TEST("a random stream of messages arrives in order") {
    std::mt19937_64 rng(8);
    Recorder r;
    std::string want;
    for (int i = 0; i < 2000; ++i) {
        const auto n = rng() % 1000;
        switch (rng() % 4) {
            case 0:
                CHECK((dispatch<Messages>(packet_of(AddOrder{n, 1, 2}), r)));
                want += "A" + std::to_string(n) + ",1,2;";
                break;
            case 1:
                CHECK((dispatch<Messages>(packet_of(Cancel{n}), r)));
                want += "X" + std::to_string(n) + ";";
                break;
            case 2:
                CHECK((dispatch<Messages>(packet_of(Heartbeat{static_cast<std::uint8_t>(n)}), r)));
                want += "H" + std::to_string(n % 256) + ";";
                break;
            default:
                CHECK((dispatch<Messages>(packet_of(Trade{0.5, static_cast<std::uint16_t>(n)}), r)));
                want += "T50," + std::to_string(n) + ";";
        }
    }
    CHECK(r.log == want);
}
