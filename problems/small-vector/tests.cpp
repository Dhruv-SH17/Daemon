#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <stdexcept>

template <class T, std::size_t N>
static std::vector<T> values(const SmallVector<T, N>& v) { return std::vector<T>(v.begin(), v.end()); }

template <class T, std::size_t N>
static bool inside(const SmallVector<T, N>& v) {
    const auto p = reinterpret_cast<std::uintptr_t>(v.data()), self = reinterpret_cast<std::uintptr_t>(&v);
    return p >= self && p < self + sizeof v;
}

SAMPLE("inline first, then the heap") {
    const auto before = jh::alloc_count();
    SmallVector<int, 2> v;
    v.push_back(1);
    v.push_back(2);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK(v.is_inline());
    CHECK(inside(v));
    v.push_back(3);
    CHECK_EQ(jh::alloc_count() - before, 1);
    CHECK(!v.is_inline());
    CHECK(v.capacity() >= 4);
    CHECK_EQ(values(v), (std::vector<int>{1, 2, 3}));
}

SAMPLE("moving an inline vector") {
    SmallVector<std::string, 4> a;
    a.emplace_back(50, 'x');
    a.push_back("bid");
    SmallVector<std::string, 4> b = std::move(a);
    CHECK(inside(b));
    CHECK_EQ(values(b), (std::vector<std::string>{std::string(50, 'x'), "bid"}));
    CHECK(a.empty());
    a.push_back("again");
    CHECK_EQ(a[0], std::string("again"));
    CHECK_EQ(b.size(), 2);
}

struct Tracked {
    static inline int live = 0, copies = 0, moves = 0;
    static inline int copies_left = -1;
    int value;
    explicit Tracked(int v) : value(v) {
        if (v < 0) throw std::invalid_argument("negative");
        ++live;
    }
    Tracked(const Tracked& o) : value(o.value) {
        if (copies_left == 0) throw std::runtime_error("copy failed");
        if (copies_left > 0) --copies_left;
        ++live, ++copies;
    }
    Tracked(Tracked&& o) noexcept : value(std::exchange(o.value, -1)) { ++live, ++moves; }
    Tracked& operator=(const Tracked& o) { value = o.value; return *this; }
    Tracked& operator=(Tracked&& o) noexcept { value = std::exchange(o.value, -1); return *this; }
    ~Tracked() { --live; }
    bool operator==(int v) const { return value == v; }
};
using TV = SmallVector<Tracked, 2>;

static TV make(int n) {
    TV v;
    for (int i = 1; i <= n; ++i) v.emplace_back(i);
    return v;
}
static void check_is(const TV& v, int n) {
    CHECK_EQ(v.size(), n);
    for (int i = 0; i < n; ++i) CHECK_EQ(v[static_cast<std::size_t>(i)].value, i + 1);
}

TEST("moving a heap vector takes its memory") {
    TV a = make(5);
    const Tracked* p = a.data();
    const auto before = jh::alloc_count();
    Tracked::moves = Tracked::copies = 0;
    TV b = std::move(a);
    CHECK(b.data() == p);
    CHECK_EQ(Tracked::moves + Tracked::copies, 0);
    CHECK_EQ(jh::alloc_count() - before, 0);
    check_is(b, 5);
    CHECK(a.empty());
    CHECK(a.is_inline());
    CHECK_EQ(a.capacity(), 2);
    a.emplace_back(1);
    check_is(a, 1);
    CHECK(inside(a));
}

TEST("every combination of move and copy assignment") {
    for (int from = 0; from <= 5; ++from)
        for (int to = 0; to <= 5; ++to) {
            {
                TV a = make(from), b = make(to), c = make(to);
                b = a;
                check_is(b, from);
                check_is(a, from);
                c = std::move(a);
                check_is(c, from);
                CHECK(a.empty());
                CHECK(a.is_inline());
                a = b;
                check_is(a, from);
            }
            CHECK_EQ(Tracked::live, 0);
        }
}

TEST("growth moves the elements") {
    TV v = make(2);
    Tracked::copies = 0;
    for (int i = 3; i <= 100; ++i) v.emplace_back(i);
    CHECK_EQ(Tracked::copies, 0);
    check_is(v, 100);
}

TEST("pushing an element of the vector itself") {
    for (int n = 1; n <= 8; ++n) {
        SmallVector<std::string, 2> v;
        for (int i = 0; i < n; ++i) v.push_back(std::string(40, static_cast<char>('a' + i)));
        v.push_back(v[0]);
        CHECK_EQ(v[static_cast<std::size_t>(n)], std::string(40, 'a'));
        CHECK_EQ(v[0], std::string(40, 'a'));
        v.push_back(std::move(v[0]));
        CHECK_EQ(v[static_cast<std::size_t>(n) + 1], std::string(40, 'a'));
    }
}

TEST("a throwing copy leaves the vector unchanged") {
    const Tracked extra(9);
    for (int n : {1, 2, 3, 4}) {
        TV v = make(n);
        const Tracked* p = v.data();
        const auto cap = v.capacity();
        Tracked::copies_left = 0;
        CHECK_THROWS_AS(v.push_back(extra), std::runtime_error);
        Tracked::copies_left = -1;
        CHECK_THROWS_AS(v.emplace_back(-1), std::invalid_argument);
        check_is(v, n);
        CHECK(v.data() == p);
        CHECK_EQ(v.capacity(), cap);
    }
    CHECK_EQ(Tracked::live, 1);
}

TEST("a throwing copy during copy construction or assignment") {
    {
        TV from = make(5), to = make(3);
        Tracked::copies_left = 3;
        CHECK_THROWS_AS(TV(from), std::runtime_error);
        CHECK_EQ(Tracked::live, 8);
        Tracked::copies_left = 2;
        CHECK_THROWS_AS(to = from, std::runtime_error);
        Tracked::copies_left = -1;
        check_is(to, 3);
        check_is(from, 5);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("self-assignment") {
    for (int n : {1, 2, 5}) {
        TV v = make(n);
        TV& same = v;
        v = same;
        check_is(v, n);
        v = std::move(same);
        check_is(v, n);
    }
}

TEST("clear, pop_back and reserve") {
    TV v = make(5);
    const auto cap = v.capacity();
    v.pop_back();
    check_is(v, 4);
    v.clear();
    CHECK(v.empty());
    CHECK_EQ(Tracked::live, 0);
    CHECK_EQ(v.capacity(), cap);
    CHECK(!v.is_inline());

    TV w = make(2);
    w.reserve(1);
    CHECK_EQ(w.capacity(), 2);
    w.reserve(10);
    CHECK(w.capacity() >= 10);
    check_is(w, 2);
    const auto before = jh::alloc_count();
    for (int i = 3; i <= 10; ++i) w.emplace_back(i);
    CHECK_EQ(jh::alloc_count() - before, 0);
    check_is(w, 10);
}

struct alignas(64) Wide { double d; };

TEST("size, alignment and noexcept") {
    CHECK((sizeof(SmallVector<int, 8>) <= 56));
    SmallVector<Wide, 1> v;
    for (int i = 0; i < 5; ++i) {
        v.push_back(Wide{1.0 * i});
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(v.data()) % 64, 0);
    }
    CHECK(std::is_nothrow_move_constructible_v<TV>);
    CHECK(std::is_nothrow_move_assignable_v<TV>);
}

TEST("move-only elements") {
    SmallVector<std::unique_ptr<int>, 1> v;
    for (int i = 0; i < 4; ++i) v.push_back(std::make_unique<int>(i));
    auto w = std::move(v);
    CHECK_EQ(*w[3], 3);
}

TEST("random operations against std::vector") {
    std::mt19937 rng(42);
    SmallVector<std::string, 3> v;
    std::vector<std::string> model;
    for (int step = 0; step < 5000; ++step) {
        const std::string s(rng() % 40, static_cast<char>('a' + rng() % 26));
        switch (rng() % 8) {
            case 0: case 1: case 2: v.push_back(s); model.push_back(s); break;
            case 3: case 4: if (!model.empty()) { v.pop_back(); model.pop_back(); } break;
            case 5: { auto copy = v; v = std::move(copy); break; }
            case 6: { auto taken = std::move(v); CHECK(v.empty()); v = taken; break; }
            default: if (rng() % 10 == 0) { v = SmallVector<std::string, 3>(); model.clear(); }
        }
        CHECK_EQ(values(v), model);
    }
}
