#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <stdexcept>

using V = Variant<int, std::string>;

SAMPLE("starts with the first type, then changes") {
    V v;
    CHECK_EQ(v.index(), 0);
    CHECK_EQ(v.get<int>(), 0);
    v = std::string("filled");
    CHECK_EQ(v.index(), 1);
    CHECK_EQ(v.get<std::string>(), std::string("filled"));
    CHECK_THROWS_AS(v.get<int>(), std::bad_variant_access);
}

SAMPLE("visit with Overloaded") {
    V v = std::string("filled");
    auto size = Overloaded{
        [](int code) { return code; },
        [](const std::string& text) { return static_cast<int>(text.size()); },
    };
    CHECK_EQ(v.visit(size), 6);
    v = 42;
    CHECK_EQ(v.visit(size), 42);
}

SAMPLE("holds and get_if") {
    V v = 7;
    CHECK(v.holds<int>());
    CHECK(!v.holds<std::string>());
    CHECK(v.get_if<std::string>() == nullptr);
    int* p = v.get_if<int>();
    CHECK(p != nullptr);
    *p = 8;
    const V& c = v;
    CHECK_EQ(c.get<int>(), 8);
    CHECK(c.get_if<int>() == p);
}

// Counts live objects, and can be told to throw when it is copied or constructed.
template <int Id>
struct Tracked {
    static inline int live = 0, copies = 0, moves = 0, assigns = 0;
    static inline bool copy_throws = false;
    int value;
    explicit Tracked(int v = 0) : value(v) {
        if (v < 0) throw std::invalid_argument("negative");
        ++live;
    }
    Tracked(const Tracked& o) : value(o.value) {
        if (copy_throws) throw std::runtime_error("copy failed");
        ++live, ++copies;
    }
    Tracked(Tracked&& o) noexcept : value(std::exchange(o.value, -1)) { ++live, ++moves; }
    Tracked& operator=(const Tracked& o) { value = o.value; ++assigns; return *this; }
    Tracked& operator=(Tracked&& o) noexcept { value = std::exchange(o.value, -1); ++assigns; return *this; }
    ~Tracked() { --live; }
};
using A = Tracked<1>;
using B = Tracked<2>;
using AB = Variant<A, B>;

TEST("copying and moving") {
    const std::string longer(100, 'x');
    V a = longer;
    V b = a;
    CHECK_EQ(a.get<std::string>(), longer);
    CHECK_EQ(b.get<std::string>(), longer);
    V c = std::move(a);
    CHECK_EQ(c.get<std::string>(), longer);
    CHECK_EQ(a.index(), 1);
    CHECK(a.get<std::string>().empty());
}

TEST("assignment between different types destroys the old value") {
    {
        AB x = A(1), y = B(2);
        CHECK_EQ(A::live, 1);
        CHECK_EQ(B::live, 1);
        x = y;
        CHECK_EQ(A::live, 0);
        CHECK_EQ(B::live, 2);
        CHECK_EQ(x.get<B>().value, 2);
        CHECK_EQ(y.get<B>().value, 2);
        y = AB(A(5));
        CHECK_EQ(B::live, 1);
        CHECK_EQ(y.get<A>().value, 5);
    }
    CHECK_EQ(A::live, 0);
    CHECK_EQ(B::live, 0);
}

TEST("assignment between equal types uses operator=") {
    AB x = A(1), y = A(2);
    A::assigns = A::copies = 0;
    x = y;
    CHECK_EQ(A::assigns, 1);
    CHECK_EQ(A::copies, 0);
    CHECK_EQ(x.get<A>().value, 2);
    x = std::move(y);
    CHECK_EQ(A::assigns, 2);
    CHECK(y.holds<A>());
}

TEST("a copy that throws leaves the left side alone") {
    AB x = A(1), y = B(2);
    B::copy_throws = true;
    CHECK_THROWS_AS(x = y, std::runtime_error);
    B::copy_throws = false;
    CHECK_EQ(x.index(), 0);
    CHECK_EQ(x.get<A>().value, 1);
    CHECK_EQ(A::live, 1);
    CHECK_EQ(B::live, 1);
}

TEST("emplace") {
    V v;
    std::string& s = v.emplace<std::string>(3, 'z');
    CHECK_EQ(s, std::string("zzz"));
    CHECK(&s == v.get_if<std::string>());
    v.emplace<std::string>("again, with enough text to need the heap");
    CHECK_EQ(v.index(), 1);
    v.emplace<int>(4);
    CHECK_EQ(v.get<int>(), 4);
}

TEST("an emplace that throws leaves no value") {
    {
        AB v = A(1);
        CHECK_THROWS_AS(v.emplace<B>(-1), std::invalid_argument);
        CHECK_EQ(A::live, 0);
        CHECK(v.index() == AB::npos);
        CHECK(!v.holds<A>());
        CHECK(!v.holds<B>());
        CHECK(v.get_if<A>() == nullptr);
        CHECK_THROWS_AS(v.get<A>(), std::bad_variant_access);
        CHECK_THROWS_AS(v.visit([](auto&) {}), std::bad_variant_access);

        AB copy = v;
        CHECK(copy.index() == AB::npos);
        AB other = B(3);
        other = v;
        CHECK(other.index() == AB::npos);
        CHECK_EQ(B::live, 0);
        v = AB(B(4));
        CHECK_EQ(v.get<B>().value, 4);
    }
    CHECK_EQ(A::live, 0);
    CHECK_EQ(B::live, 0);
}

TEST("self-assignment by copy") {
    V v = std::string(50, 's');
    V& same = v;
    v = same;
    CHECK_EQ(v.get<std::string>(), std::string(50, 's'));
}

TEST("visit can change the value and return a reference") {
    Variant<int, long> v = 5L;
    v.visit([](auto& x) { x += 1; });
    CHECK_EQ(v.get<long>(), 6);
    int hits = 0;
    auto count = [&](const auto&) -> int& { return ++hits; };
    const auto& c = v;
    c.visit(count) = 10;
    CHECK_EQ(hits, 10);
    CHECK((std::is_same_v<decltype(c.visit(count)), int&>));
}

TEST("only exact types convert") {
    CHECK((std::is_constructible_v<V, int>));
    CHECK((std::is_constructible_v<V, const std::string&>));
    CHECK((!std::is_constructible_v<V, const char*>));
    CHECK((!std::is_constructible_v<V, double>));
}

struct alignas(32) Wide { char c[32]; };

TEST("size, alignment and triviality") {
    CHECK((sizeof(Variant<char>) <= 2));
    CHECK((sizeof(Variant<char, double>) <= 16));
    CHECK((sizeof(Variant<char, std::string>) <= sizeof(std::string) + alignof(std::string)));
    CHECK((sizeof(Variant<char, Wide>) <= 64));
    CHECK((alignof(Variant<char, Wide>) == 32));
    CHECK((std::is_trivially_destructible_v<Variant<int, double>>));
    CHECK((!std::is_trivially_destructible_v<V>));
    CHECK(std::is_nothrow_move_constructible_v<V>);
    CHECK(std::is_nothrow_move_assignable_v<V>);
}

TEST("move-only types, and no allocation") {
    const auto before = jh::alloc_count();
    {
        Variant<int, std::unique_ptr<int>> v = std::unique_ptr<int>();
        auto w = std::move(v);
        w = 3;
        CHECK_EQ(w.get<int>(), 3);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("random operations against a simple model") {
    std::mt19937 rng(41);
    {
        Variant<A, B, std::string> v[4];
        std::string model[4] = {"A0", "A0", "A0", "A0"};
        auto show = Overloaded{[](const A& a) { return "A" + std::to_string(a.value); },
                               [](const B& b) { return "B" + std::to_string(b.value); },
                               [](const std::string& s) { return s; }};
        for (int step = 0; step < 5000; ++step) {
            const auto i = rng() % 4, j = rng() % 4;
            const int x = static_cast<int>(rng() % 100);
            switch (rng() % 5) {
                case 0: v[i] = A(x); model[i] = "A" + std::to_string(x); break;
                case 1: v[i].emplace<B>(x); model[i] = "B" + std::to_string(x); break;
                case 2: model[i] = std::string(static_cast<std::size_t>(x), 's'); v[i] = model[i]; break;
                case 3: v[i] = v[j]; model[i] = model[j]; break;
                default: { auto tmp = v[j]; v[i] = std::move(tmp); model[i] = model[j]; }
            }
            CHECK_EQ(v[i].visit(show), model[i]);
        }
    }
    CHECK_EQ(A::live, 0);
    CHECK_EQ(B::live, 0);
}
