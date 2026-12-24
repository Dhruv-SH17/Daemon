#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

// No default constructor. Counts every operation, and throws from the next copy or construction when told to.
struct Probe {
    static inline int live = 0, constructed = 0, copy_assigned = 0, move_assigned = 0;
    static inline bool fail = false;
    int v;
    static void maybe_throw() {
        if (std::exchange(fail, false)) throw std::runtime_error("constructor failed");
    }
    explicit Probe(int x) : v(x) { maybe_throw(); ++live; ++constructed; }
    Probe(const Probe& o) : v(o.v) { maybe_throw(); ++live; ++constructed; }
    Probe(Probe&& o) : v(o.v) { maybe_throw(); o.v = -1; ++live; ++constructed; }
    Probe& operator=(const Probe& o) { v = o.v; ++copy_assigned; return *this; }
    Probe& operator=(Probe&& o) { v = o.v; o.v = -1; ++move_assigned; return *this; }
    ~Probe() { --live; }
};

SAMPLE("empty, emplace, reset") {
    Optional<std::string> name;
    CHECK(!name.has_value());
    CHECK_EQ(name.value_or("unknown"), "unknown");
    Optional<std::string> from_value(std::string("AAPL"));
    CHECK(from_value.has_value());
    CHECK_EQ(name.emplace(3, 'x'), "xxx");
    CHECK(name.has_value());
    CHECK_EQ(*name, "xxx");
    CHECK_EQ(name->size(), 3);
    CHECK_EQ(name.value_or("unknown"), "xxx");
    name.reset();
    CHECK(!name.has_value());
}

SAMPLE("value() throws when empty") {
    Optional<int> o(5);
    CHECK(static_cast<bool>(o));
    CHECK_EQ(o.value(), 5);
    o.value() = 6;
    CHECK_EQ(std::as_const(o).value(), 6);
    o.reset();
    CHECK_THROWS_AS(o.value(), std::bad_optional_access);
    CHECK_THROWS_AS(std::as_const(o).value(), std::bad_optional_access);
}

SAMPLE("trivially destructible exactly when T is") {
    CHECK(std::is_trivially_destructible_v<Optional<int>>);
    CHECK(!std::is_trivially_destructible_v<Optional<std::string>>);
}

TEST("an empty Optional contains no T, and each T is destroyed once") {
    {
        Optional<Probe> o;
        CHECK_EQ(Probe::constructed, 0);
        o.emplace(1);
        CHECK_EQ(Probe::live, 1);
        o.emplace(2);
        CHECK_EQ(o->v, 2);
        CHECK_EQ(Probe::live, 1);
        o.reset();
        CHECK_EQ(Probe::live, 0);
        o.reset();
        CHECK_EQ(Probe::live, 0);
        o.emplace(3);
    }
    CHECK_EQ(Probe::live, 0);
}

TEST("size, and no allocation") {
    CHECK(sizeof(Optional<char>) <= 2);
    CHECK(sizeof(Optional<double>) <= 16);
    CHECK(sizeof(Optional<std::string>) <= sizeof(std::string) + alignof(std::string));
    const auto before = jh::alloc_count();
    Optional<long> a(1L), b(a);
    b.emplace(2L);
    a = b;
    CHECK_EQ(*a, 2);
    CHECK_EQ(jh::alloc_count() - before, 0);
    struct alignas(64) Line { int x; };
    Optional<Line> l;
    l.emplace(Line{4});
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(&*l) % 64, 0);
}

TEST("copy and move construction") {
    {
        Optional<Probe> a;
        a.emplace(7);
        Optional<Probe> b(a);
        CHECK(b.has_value());
        CHECK_EQ(b->v, 7);
        CHECK_EQ(a->v, 7);
        Optional<Probe> c(std::move(a));
        CHECK_EQ(c->v, 7);
        CHECK_MSG(a.has_value(), "a moved-from Optional should still hold a (moved-from) value");
        CHECK_EQ(a->v, -1);
        CHECK_EQ(Probe::live, 3);
        const Optional<Probe> empty;
        Optional<Probe> d(empty);
        CHECK(!d.has_value());
        Optional<Probe> e(std::move(d));
        CHECK(!e.has_value());
    }
    CHECK_EQ(Probe::live, 0);
}

TEST("assignment: all four cases, by copy and by move") {
    for (int left = 0; left < 2; ++left)
        for (int right = 0; right < 2; ++right)
            for (int by_move = 0; by_move < 2; ++by_move) {
                {
                    Optional<Probe> a, b;
                    if (left) a.emplace(1);
                    if (right) b.emplace(2);
                    Probe::constructed = Probe::copy_assigned = Probe::move_assigned = 0;
                    if (by_move) a = std::move(b);
                    else a = b;
                    CHECK_EQ(a.has_value(), right == 1);
                    CHECK_EQ(b.has_value(), right == 1);
                    if (right) CHECK_EQ(a->v, 2);
                    if (right) CHECK_EQ(b->v, by_move ? -1 : 2);
                    CHECK_EQ(Probe::constructed, (!left && right) ? 1 : 0);
                    CHECK_EQ(Probe::copy_assigned, (left && right && !by_move) ? 1 : 0);
                    CHECK_EQ(Probe::move_assigned, (left && right && by_move) ? 1 : 0);
                    CHECK_EQ(Probe::live, 2 * right);
                }
                CHECK_EQ(Probe::live, 0);
            }
}

TEST("self-assignment") {
    Optional<std::string> o(std::string(50, 'q'));
    auto& self = o;
    o = self;
    CHECK(o.has_value());
    CHECK_EQ(*o, std::string(50, 'q'));
    Optional<std::string> e;
    auto& empty_self = e;
    e = empty_self;
    CHECK(!e.has_value());
}

TEST("a throwing constructor leaves the Optional empty") {
    {
        Optional<Probe> o;
        Probe::fail = true;
        CHECK_THROWS_AS(o.emplace(1), std::runtime_error);
        CHECK(!o.has_value());

        o.emplace(1);
        Probe::fail = true;
        CHECK_THROWS_AS(o.emplace(2), std::runtime_error);
        CHECK_MSG(!o.has_value(), "emplace threw after destroying the old value, so it must be empty");
        CHECK_EQ(Probe::live, 0);

        Optional<Probe> source;
        source.emplace(3);
        Probe::fail = true;
        CHECK_THROWS_AS(o = source, std::runtime_error);
        CHECK(!o.has_value());
        Probe::fail = true;
        CHECK_THROWS_AS(o = std::move(source), std::runtime_error);
        CHECK(!o.has_value());
        Probe::fail = true;
        CHECK_THROWS_AS(Optional<Probe>(source), std::runtime_error);
        CHECK_EQ(Probe::live, 1);
        CHECK_EQ(source->v, 3);
        o = source;
        CHECK_EQ(o->v, 3);
    }
    CHECK_EQ(Probe::live, 0);
}

TEST("move-only types") {
    using Ptr = std::unique_ptr<int>;
    Optional<Ptr> a(std::make_unique<int>(1));
    Optional<Ptr> b(std::move(a));
    CHECK(b.has_value());
    CHECK_EQ(**b, 1);
    CHECK(*a == nullptr);
    Optional<Ptr> c;
    c = std::move(b);
    CHECK_EQ(**c, 1);
    c = Optional<Ptr>(std::make_unique<int>(2));
    CHECK_EQ(**c, 2);
    Ptr out = *std::move(c);
    CHECK_EQ(*out, 2);
    CHECK(*c == nullptr);
    c.emplace(std::make_unique<int>(3));
    out = std::move(c).value_or(nullptr);
    CHECK_EQ(*out, 3);
    out = Optional<Ptr>().value_or(std::make_unique<int>(4));
    CHECK_EQ(*out, 4);
}

TEST("value_or copies from an lvalue and moves from an rvalue") {
    const std::string text(60, 'v');
    Optional<std::string> o(text);
    CHECK_EQ(o.value_or("none"), text);
    CHECK_EQ(*o, text);
    const auto before = jh::alloc_count();
    const std::string moved = std::move(o).value_or("none");
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(moved, text);
    CHECK_EQ(Optional<double>().value_or(3), 3.0);
    const Optional<int> zero(0);
    CHECK_EQ(zero.value_or(9), 0);
}

struct ThrowingAssign {
    ThrowingAssign() = default;
    ThrowingAssign(ThrowingAssign&&) noexcept {}
    ThrowingAssign& operator=(ThrowingAssign&&) noexcept(false) { return *this; }
};

TEST("type properties") {
    CHECK(std::is_nothrow_move_constructible_v<Optional<std::string>>);
    CHECK(std::is_nothrow_move_assignable_v<Optional<std::string>>);
    CHECK(!std::is_nothrow_move_constructible_v<Optional<Probe>>);
    CHECK(!std::is_nothrow_move_assignable_v<Optional<Probe>>);
    CHECK(std::is_nothrow_move_constructible_v<Optional<ThrowingAssign>>);
    CHECK(!std::is_nothrow_move_assignable_v<Optional<ThrowingAssign>>);
    CHECK_MSG((!std::is_convertible_v<Optional<int>, bool>), "operator bool must be explicit");
    CHECK((std::is_same_v<decltype(*std::declval<Optional<int>>()), int&&>));
    CHECK((std::is_same_v<decltype(*std::declval<const Optional<int>&>()), const int&>));
}
