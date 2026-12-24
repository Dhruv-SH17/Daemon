#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>
#include <vector>

#define CHECK_LAYOUT(layout, want_size, want_align, want_padding) \
    do {                                                          \
        const Layout got = (layout);                              \
        CHECK_EQ(got.size, std::size_t{want_size});               \
        CHECK_EQ(got.align, std::size_t{want_align});             \
        CHECK_EQ(got.padding, std::size_t{want_padding});         \
    } while (0)

SAMPLE("Order is 32 bytes") {
    CHECK_EQ(sizeof(Order), 32);
}

SAMPLE("layout of { char; double; short }") {
    static constexpr Field fields[] = {{1, 1}, {8, 8}, {2, 2}};
    constexpr Layout l = layout_of(fields);
    CHECK_LAYOUT(l, 24, 8, 13);
    constexpr std::size_t best = smallest_size(fields);
    CHECK_EQ(best, 16);
}

TEST("an Order never crosses a cache line") {
    CHECK_MSG(alignof(Order) >= 32, "alignof(Order) is " + std::to_string(alignof(Order)) +
                                        ", so a 32-byte Order can start near the end of a cache line");
    std::vector<Order> v(33);
    for (const Order& o : v) {
        const auto first = reinterpret_cast<std::uintptr_t>(&o);
        CHECK_EQ(first / 64, (first + sizeof(Order) - 1) / 64);
    }
}

// Stores a value in the member, reads it back, and compares it with the original.
#define CHECK_HOLDS(member, value)                                             \
    do {                                                                       \
        Order o{};                                                             \
        const auto want = (value);                                             \
        o.member = static_cast<std::remove_cvref_t<decltype(o.member)>>(want); \
        CHECK_EQ(o.member, want);                                              \
    } while (0)

TEST("id, price and timestamp keep their range") {
    CHECK_HOLDS(id, std::numeric_limits<std::uint64_t>::max());
    CHECK_HOLDS(id, std::uint64_t{0});
    CHECK_HOLDS(price, std::numeric_limits<std::int64_t>::max());
    CHECK_HOLDS(price, std::numeric_limits<std::int64_t>::min());
    CHECK_HOLDS(price, std::int64_t{-1});
    CHECK_HOLDS(timestamp, std::int64_t{7'258'118'400'000'000'000});
    CHECK_HOLDS(timestamp, std::int64_t{1'700'000'000'123'456'789});
}

TEST("quantity and instrument keep their range") {
    for (std::int64_t q : {0LL, 1LL, 65'536LL, 2'147'483'648LL, 4'000'000'000LL}) CHECK_HOLDS(quantity, q);
    for (std::int64_t i : {0LL, 255LL, 256LL, 32'768LL, 60'000LL}) CHECK_HOLDS(instrument, i);
}

TEST("side and type keep every enumerator, and members don't overlap") {
    Order o{};
    o.id = ~std::uint64_t{0};
    o.price = -1;
    o.timestamp = 5;
    o.quantity = 6;
    o.instrument = 7;
    const Side sides[] = {Side::Buy, Side::Sell};
    const OrderType types[] = {OrderType::Limit, OrderType::Market, OrderType::Stop, OrderType::Iceberg};
    for (int s = 0; s < 2; ++s)
        for (int t = 0; t < 4; ++t) {
            o.side = sides[s];
            o.type = types[t];
            for (int i = 0; i < 2; ++i) CHECK((o.side == sides[i]) == (i == s));
            for (int i = 0; i < 4; ++i) CHECK((o.type == types[i]) == (i == t));
        }
    CHECK_EQ(o.id, ~std::uint64_t{0});
    CHECK_EQ(o.price, -1);
    CHECK_EQ(o.timestamp, 5);
    CHECK_EQ(o.quantity, 6);
    CHECK_EQ(o.instrument, 7);
}

TEST("no fields, and one field") {
    CHECK_LAYOUT(layout_of({}), 0, 1, 0);
    CHECK_EQ(smallest_size({}), 0);
    const Field one[] = {{24, 8}};
    CHECK_LAYOUT(layout_of(one), 24, 8, 0);
    CHECK_EQ(smallest_size(one), 24);
}

template <class T> constexpr Field field_of{sizeof(T), alignof(T)};
struct alignas(64) Line { char c[64]; };
struct R1 { char a; int b; char c; };
struct R2 { double a; char b; };
struct R3 { char a[3]; short b; char c; long d; char e; };
struct R4 { char a; Line b; int c; };
struct R5 { int a; std::uint64_t b; int c; std::int64_t d; int e; std::int64_t f; long long g; };

#define CHECK_REAL(Struct, used, ...)                                                              \
    do {                                                                                           \
        const Field fields[] = {__VA_ARGS__};                                                      \
        CHECK_LAYOUT(layout_of(fields), sizeof(Struct), alignof(Struct), sizeof(Struct) - (used)); \
    } while (0)

TEST("matches the compiler on real structs") {
    CHECK_REAL(R1, 6, field_of<char>, field_of<int>, field_of<char>);
    CHECK_REAL(R2, 9, field_of<double>, field_of<char>);
    CHECK_REAL(R3, 15, field_of<char[3]>, field_of<short>, field_of<char>, field_of<long>, field_of<char>);
    CHECK_REAL(R4, 69, field_of<char>, field_of<Line>, field_of<int>);
    CHECK_REAL(R5, 44, field_of<int>, field_of<long>, field_of<int>, field_of<long>, field_of<int>,
               field_of<long>, field_of<long long>);
}

TEST("smallest_size agrees with trying every order") {
    std::mt19937 rng(7);
    for (int round = 0; round < 300; ++round) {
        std::vector<Field> fields(1 + rng() % 5);
        for (Field& f : fields) {
            f.align = std::size_t{1} << (rng() % 5);
            f.size = f.align * (1 + rng() % 3);
        }
        std::vector<std::size_t> order(fields.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::size_t best = std::numeric_limits<std::size_t>::max();
        do {
            std::size_t end = 0, align = 1;
            for (std::size_t i : order) {
                while (end % fields[i].align) ++end;
                end += fields[i].size;
                align = std::max(align, fields[i].align);
            }
            while (end % align) ++end;
            best = std::min(best, end);
        } while (std::next_permutation(order.begin(), order.end()));
        CHECK_EQ(smallest_size(fields), best);
    }
}
