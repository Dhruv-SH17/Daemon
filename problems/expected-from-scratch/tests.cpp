#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <charconv>
#include <memory>

using Parsed = Expected<int, std::string>;
static Parsed parse(std::string_view s) {
    int x = 0;
    auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), x);
    if (error != std::errc{} || end != s.data() + s.size()) return Unexpected{std::string("not a number")};
    return x;
}

SAMPLE("the example") {
    auto twice = [](int x) { return x * 2; };
    CHECK_EQ(parse("12").transform(twice).value_or(0), 24);
    CHECK_EQ(parse("x").transform(twice).value_or(0), 0);
    CHECK_EQ(parse("x").error(), "not a number");
}

SAMPLE("the state, and the value") {
    Parsed good = parse("7"), bad = parse("");
    CHECK(good.has_value() && static_cast<bool>(good));
    CHECK(!bad.has_value() && !static_cast<bool>(bad));
    CHECK_EQ(*good, 7);
    *good = 8;
    CHECK_EQ(good.value(), 8);
    bad.error() += '!';
    CHECK_EQ(bad.error(), "not a number!");
}

TEST("value throws the error") {
    const Parsed bad = parse("x");
    bool caught = false;
    try {
        (void)bad.value();
    } catch (const BadExpectedAccess<std::string>& e) {
        caught = e.error() == "not a number";
    }
    CHECK_MSG(caught, "value() should throw a BadExpectedAccess with the error in it");
    CHECK_EQ(bad.error(), "not a number");
}

TEST("the same type for both") {
    Expected<int, int> v(1), e(Unexpected{2});
    CHECK(v.has_value());
    CHECK(!e.has_value());
    CHECK_EQ(*v, 1);
    CHECK_EQ(e.error(), 2);
}

// Counts the live objects of each type, and throws from a copy or move when asked to.
template <int Id> struct Tracked {
    static inline int live = 0, copies = 0, throw_in = 0;
    int v;
    std::unique_ptr<int> memory = std::make_unique<int>(0);  // so that a missed destructor is a leak
    static void step() {
        if (throw_in > 0 && --throw_in == 0) throw 99;
    }
    explicit Tracked(int v) : v(v) { ++live; }
    Tracked(const Tracked& o) : v(o.v) { step(); ++copies; ++live; }
    Tracked(Tracked&& o) noexcept(Id == 2) : v(o.v) {
        if constexpr (Id == 1) step();
        o.v = -1;
        ++live;
    }
    Tracked& operator=(const Tracked& o) { step(); v = o.v; ++copies; return *this; }
    Tracked& operator=(Tracked&& o) noexcept(Id == 2) { v = o.v; if (this != &o) o.v = -1; return *this; }
    ~Tracked() { --live; }
};
using Val = Tracked<1>;
using Err = Tracked<2>;
using X = Expected<Val, Err>;
static X val(int v) { return X(Val(v)); }
static X err(int v) { return X(Unexpected<Err>{Err(v)}); }
static void check_is(const X& x, bool ok, int v) {
    CHECK_EQ(x.has_value(), ok);
    CHECK_EQ(ok ? (*x).v : x.error().v, v);
}

TEST("exactly one object exists") {
    {
        X a = val(1), b = err(2);
        CHECK_EQ(Val::live, 1);
        CHECK_EQ(Err::live, 1);
        X c = a, d = b, e = std::move(a), f = std::move(b);
        CHECK_EQ(Val::live, 3);
        CHECK_EQ(Err::live, 3);
        check_is(c, true, 1);
        check_is(d, false, 2);
        check_is(e, true, 1);
        check_is(f, false, 2);
        CHECK(a.has_value());   // moved from, but still the same kind
        CHECK(!b.has_value());
    }
    CHECK_EQ(Val::live, 0);
    CHECK_EQ(Err::live, 0);
}

TEST("every kind of assignment") {
    for (bool from_ok : {true, false})
        for (bool to_ok : {true, false})
            for (bool move : {true, false}) {
                {
                    X from = from_ok ? val(5) : err(5), to = to_ok ? val(6) : err(6);
                    if (move) to = std::move(from);
                    else to = from;
                    check_is(to, from_ok, 5);
                    CHECK_EQ(from.has_value(), from_ok);
                    if (!move) check_is(from, from_ok, 5);
                    CHECK_EQ(Val::live, from_ok ? 2 : 0);
                    CHECK_EQ(Err::live, from_ok ? 0 : 2);
                }
                CHECK_EQ(Val::live + Err::live, 0);
            }
}

TEST("assigning to itself") {
    X a = val(3), b = err(4);
    X &ra = a, &rb = b;
    a = ra;
    b = rb;
    check_is(a, true, 3);
    check_is(b, false, 4);
    a = std::move(ra);
    b = std::move(rb);
    check_is(a, true, 3);
    check_is(b, false, 4);
}

TEST("a throw while a value replaces an error") {
    for (bool move : {true, false})
        for (int at = 1; at <= 4; ++at) {
            {
                X from = val(5), to = err(6);
                bool threw = false;
                Val::throw_in = at;
                try {
                    if (move) to = std::move(from);
                    else to = from;
                } catch (int) {
                    threw = true;
                }
                Val::throw_in = 0;
                CHECK_MSG(threw || at > 1, "the test expected the first copy or move to throw");
                if (threw) check_is(to, false, 6);
                else check_is(to, true, 5);
            }
            CHECK_EQ(Val::live + Err::live, 0);
        }
}

TEST("a throw while an error replaces a value") {
    {
        X from = err(5), to = val(6);
        Err::throw_in = 1;
        CHECK_THROWS_AS(to = from, int);
        check_is(to, true, 6);
    }
    CHECK_EQ(Val::live + Err::live, 0);
}

TEST("and_then and transform stop at an error") {
    int calls = 0;
    auto positive = [&](int x) -> Parsed {
        ++calls;
        if (x > 0) return x;
        return Unexpected{std::string("not positive")};
    };
    CHECK_EQ(*parse("5").and_then(positive), 5);
    CHECK_EQ(parse("-5").and_then(positive).error(), "not positive");
    CHECK_EQ(calls, 2);
    CHECK_EQ(parse("x").and_then(positive).error(), "not a number");
    CHECK_EQ(parse("x").transform([&](int) { return ++calls; }).error(), "not a number");
    CHECK_EQ(calls, 2);
}

TEST("they can change the value's type") {
    const Parsed p = parse("65");
    auto s = p.transform([](int x) { return std::string(3, static_cast<char>(x)); });
    CHECK((std::is_same_v<decltype(s), Expected<std::string, std::string>>));
    CHECK_EQ(*s, "AAA");
    CHECK_EQ(s->size(), 3u);
    auto n = s.and_then([](const std::string& t) { return Expected<std::size_t, std::string>(t.size()); });
    CHECK_EQ(*n, 3u);
}

TEST("an rvalue moves, and never copies") {
    using Box = Expected<std::unique_ptr<int>, std::unique_ptr<int>>;
    auto make = [](int x) { return Box(std::make_unique<int>(x)); };
    CHECK_EQ(*make(1).value(), 1);
    CHECK_EQ(*std::unique_ptr<int>(*make(2)), 2);
    CHECK_EQ(*make(3).value_or(nullptr), 3);
    CHECK_EQ(*make(4).transform([](std::unique_ptr<int> p) { return p; }).value(), 4);
    CHECK_EQ(*make(5).and_then([](std::unique_ptr<int> p) { return Box(std::move(p)); }).value(), 5);
    Box e(Unexpected{std::make_unique<int>(6)});
    auto moved = std::move(e).transform([](std::unique_ptr<int>) { return 0; });
    CHECK_EQ(*moved.error(), 6);
    Val::copies = Err::copies = 0;
    (void)val(1).transform([](const Val& v) { return v.v; });
    (void)err(1).transform([](const Val& v) { return v.v; });
    CHECK_EQ(Val::copies + Err::copies, 0);
}

TEST("value_or converts, and leaves an lvalue alone") {
    Expected<std::string, int> good(std::string("a value too long for the small buffer")), bad(Unexpected{1});
    CHECK_EQ(good.value_or("other"), "a value too long for the small buffer");
    CHECK_EQ(good.value_or("other"), "a value too long for the small buffer");
    CHECK_EQ(bad.value_or("other"), "other");
}

TEST("nothing is allocated, and the two share their space") {
    const auto before = jh::alloc_count();
    Expected<long, int> a(1L), b(Unexpected{2});
    a = b;
    b = Expected<long, int>(3L);
    const auto after = jh::alloc_count();
    CHECK_EQ(after - before, 0u);
    CHECK_EQ(a.error(), 2);
    CHECK_EQ(*b, 3);
    CHECK_EQ(sizeof(Expected<long, long>), 2 * sizeof(long));
}
