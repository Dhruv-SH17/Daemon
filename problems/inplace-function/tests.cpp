#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Order {
    int id;
    int get() const { return id; }
    int plus(int x) { return id += x; }
};

SAMPLE("holds a lambda with a move-only capture") {
    auto order = std::make_unique<Order>(Order{1});
    InplaceFunction<int(int)> f = [o = std::move(order)](int qty) { return o->id + qty; };
    CHECK(static_cast<bool>(f));
    CHECK_EQ(f(10), 11);
}

SAMPLE("moving leaves the source empty") {
    int base = 1;
    InplaceFunction<int(int)> f = [&base](int x) { return base + x; };
    InplaceFunction<int(int)> g = std::move(f);
    CHECK(static_cast<bool>(g));
    CHECK_EQ(g(20), 21);
    CHECK(!f);
    CHECK_THROWS_AS(f(1), std::bad_function_call);
}

SAMPLE("callables that are too large are rejected at compile time") {
    auto big = [data = std::array<char, 64>{}](int x) { return x + data[0]; };
    CHECK((!std::is_constructible_v<InplaceFunction<int(int), 48>, decltype(big)>));
    CHECK((std::is_constructible_v<InplaceFunction<int(int), 64>, decltype(big)>));
}

template <std::size_t N>
struct Sized {
    char bytes[N];
    int operator()() const { return bytes[N - 1]; }
};
struct alignas(32) OverAligned {
    int operator()() const { return 1; }
};
struct ThrowingMove {
    ThrowingMove() = default;
    ThrowingMove(const ThrowingMove&) = default;
    ThrowingMove(ThrowingMove&&) noexcept(false) {}
    int operator()() const { return 1; }
};
struct OnlyRvalueCall {
    int operator()() && { return 1; }
};

TEST("the constructor's constraints") {
    using F16 = InplaceFunction<int(), 16>;
    CHECK((std::is_constructible_v<F16, Sized<16>>));
    CHECK((!std::is_constructible_v<F16, Sized<17>>));
    CHECK((!std::is_constructible_v<F16, Sized<17>&>));
    CHECK((std::is_constructible_v<InplaceFunction<int(), 1>, Sized<1>>));
    CHECK((!std::is_constructible_v<InplaceFunction<int(), 64>, OverAligned>));
    CHECK_MSG((!std::is_constructible_v<F16, ThrowingMove>), "a callable whose move may throw was accepted");
    CHECK_MSG((!std::is_constructible_v<F16, OnlyRvalueCall>), "the callable must be callable as an lvalue");

    auto takes_int = [](int x) { return x; };
    CHECK((std::is_constructible_v<InplaceFunction<int(int)>, decltype(takes_int)>));
    CHECK((std::is_constructible_v<InplaceFunction<void(int)>, decltype(takes_int)>));
    CHECK((!std::is_constructible_v<InplaceFunction<int()>, decltype(takes_int)>));
    CHECK((!std::is_constructible_v<InplaceFunction<int(std::string)>, decltype(takes_int)>));
    CHECK((!std::is_constructible_v<InplaceFunction<std::string(int)>, decltype(takes_int)>));
    CHECK((!std::is_constructible_v<InplaceFunction<int()>, int>));

    auto move_only = [p = std::unique_ptr<int>()] { return p ? 1 : 0; };
    CHECK((std::is_constructible_v<InplaceFunction<int()>, decltype(move_only)>));
    CHECK_MSG((!std::is_constructible_v<InplaceFunction<int()>, decltype(move_only)&>),
              "copying a move-only callable was accepted");
}

TEST("move-only, noexcept moves, and size") {
    using F = InplaceFunction<int()>;
    CHECK(!std::is_copy_constructible_v<F>);
    CHECK(!std::is_copy_assignable_v<F>);
    CHECK((!std::is_constructible_v<F, F&>));
    CHECK(std::is_nothrow_move_constructible_v<F>);
    CHECK(std::is_nothrow_move_assignable_v<F>);
    CHECK((!std::is_convertible_v<F, bool>));
    CHECK((sizeof(InplaceFunction<int(), 16>) <= 32));
    CHECK((sizeof(InplaceFunction<int(), 48>) <= 64));
}

TEST("a callable of exactly the capacity") {
    Sized<48> s{};
    for (int i = 0; i < 48; ++i) s.bytes[i] = static_cast<char>(i);
    InplaceFunction<int(), 48> f(s);
    InplaceFunction<int(), 48> g(std::move(f));
    CHECK_EQ(g(), 47);
}

struct Tracked {
    static inline int live = 0;
    int id;
    explicit Tracked(int i) : id(i) { ++live; }
    Tracked(const Tracked& o) : id(o.id) { ++live; }
    Tracked(Tracked&& o) noexcept : id(o.id) { ++live; }
    ~Tracked() { --live; }
    int operator()() const { return id; }
};

TEST("every callable is destroyed exactly once") {
    {
        InplaceFunction<int()> f = Tracked(1);
        CHECK_EQ(Tracked::live, 1);
        CHECK_EQ(f(), 1);
        InplaceFunction<int()> g = std::move(f);
        CHECK_MSG(Tracked::live == 1, "after a move, the source's callable should be gone");
        g = Tracked(2);
        CHECK_EQ(Tracked::live, 1);
        CHECK_EQ(g(), 2);
        g = InplaceFunction<int()>();
        CHECK_EQ(Tracked::live, 0);
        CHECK(!g);
        g = Tracked(3);
        g.reset();
        CHECK_EQ(Tracked::live, 0);
        CHECK(!g);
        g.reset();
        f = Tracked(4);
        CHECK_EQ(f(), 4);
        auto& self = f;
        f = std::move(self);
        CHECK(static_cast<bool>(f));
        CHECK_EQ(f(), 4);
        CHECK_EQ(Tracked::live, 1);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("captures are moved properly, not copied byte by byte") {
    // libstdc++'s short std::string holds a pointer into itself.
    std::string shorter = "AAPL", longer(100, 'x');
    InplaceFunction<std::string(), 64> f = [shorter] { return shorter; };
    InplaceFunction<std::string(), 64> g = [longer] { return longer; };
    std::vector<InplaceFunction<std::string(), 64>> v;
    v.push_back(std::move(f));
    v.push_back(std::move(g));
    for (int i = 0; i < 20; ++i) v.emplace_back([i] { return std::to_string(i); });
    CHECK_EQ(v[0](), shorter);
    CHECK_EQ(v[1](), longer);
    for (std::size_t i = 0; i < 20; ++i) CHECK_EQ(v[i + 2](), std::to_string(i));
    std::swap(v[0], v[1]);
    CHECK_EQ(v[0](), longer);
    CHECK_EQ(v[1](), shorter);
}

TEST("state persists between calls") {
    InplaceFunction<int()> f = [n = 0]() mutable { return ++n; };
    CHECK_EQ(f(), 1);
    CHECK_EQ(f(), 2);
    InplaceFunction<int()> g = std::move(f);
    CHECK_EQ(g(), 3);
}

static int twice(int x) { return 2 * x; }

TEST("function pointers and pointers to member functions") {
    InplaceFunction<int(int)> f = twice;
    CHECK(static_cast<bool>(f));
    CHECK_EQ(f(4), 8);
    f = &twice;
    CHECK_EQ(f(5), 10);
    Order o{7};
    InplaceFunction<int(const Order&)> get = &Order::get;
    CHECK_EQ(get(o), 7);
    InplaceFunction<int(Order&, int)> plus = &Order::plus;
    CHECK_EQ(plus(o, 3), 10);
    CHECK_EQ(o.id, 10);
}

TEST("arguments and results are forwarded") {
    InplaceFunction<std::unique_ptr<int>(std::unique_ptr<int>)> bump = [](std::unique_ptr<int> p) {
        ++*p;
        return p;
    };
    CHECK(static_cast<bool>(bump));
    const std::unique_ptr<int> bumped = bump(std::make_unique<int>(1));
    CHECK_EQ(*bumped, 2);
    InplaceFunction<void(int&)> set = [](int& x) { x = 9; };
    int x = 0;
    set(x);
    CHECK_EQ(x, 9);
    InplaceFunction<int&(int&)> same = [](int& y) -> int& { return y; };
    CHECK(&same(x) == &x);
    InplaceFunction<void()> discards = [&x] { return ++x; };
    discards();
    CHECK_EQ(x, 10);
    InplaceFunction<double(int)> widens = [](int v) { return v; };
    CHECK_EQ(widens(3), 3.0);
}

TEST("exceptions reach the caller, and empty calls throw") {
    InplaceFunction<void(bool)> f = [](bool fail) {
        if (fail) throw std::runtime_error("callback failed");
    };
    CHECK(static_cast<bool>(f));
    f(false);
    CHECK_THROWS_AS(f(true), std::runtime_error);
    CHECK(static_cast<bool>(f));
    InplaceFunction<int()> empty;
    CHECK(!empty);
    CHECK_THROWS_AS(empty(), std::bad_function_call);
}

TEST("nothing allocates") {
    std::array<long, 6> payload{1, 2, 3, 4, 5, 6};  // 48 bytes, too big for std::function's own buffer
    const auto before = jh::alloc_count();
    InplaceFunction<long(long), 48> f = [payload](long x) { return payload[5] + x; };
    InplaceFunction<long(long), 48> g = std::move(f);
    f = std::move(g);
    CHECK_EQ(f(1), 7);
    f = [](long x) { return x; };
    CHECK_EQ(f(1), 1);
    CHECK_EQ(jh::alloc_count() - before, 0);
}
