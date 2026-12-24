#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <stdexcept>
#include <string>

// Counts copies, moves and live objects, and can throw from the n-th copy (or potentially-throwing move).
// It has no default constructor.
template <bool NoexceptMove>
struct Tracked {
    static inline int live = 0, copies = 0, moves = 0, countdown = -1;
    int v;
    static void maybe_throw() {
        if (countdown >= 0 && countdown-- == 0) throw std::runtime_error("copy failed");
    }
    explicit Tracked(int x) : v(x) { ++live; }
    Tracked(const Tracked& o) : v(o.v) {
        maybe_throw();
        ++live;
        ++copies;
    }
    Tracked(Tracked&& o) noexcept(NoexceptMove) : v(o.v) {
        if constexpr (!NoexceptMove) maybe_throw();
        o.v = -1;
        ++live;
        ++moves;
    }
    Tracked& operator=(const Tracked& o) {
        maybe_throw();
        v = o.v;
        ++copies;
        return *this;
    }
    Tracked& operator=(Tracked&& o) noexcept(NoexceptMove) {
        if constexpr (!NoexceptMove) maybe_throw();
        v = o.v;
        o.v = -1;
        ++moves;
        return *this;
    }
    ~Tracked() { --live; }
};
using Safe = Tracked<true>;    // noexcept move
using Risky = Tracked<false>;  // the move constructor may throw

template <class T>
void fill(Vector<T>& v, int n) {
    v.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) v.emplace_back(i);
}

template <class T>
void fill_to_capacity(Vector<T>& v) {
    while (v.size() < v.capacity()) v.emplace_back(static_cast<int>(v.size()));
}

SAMPLE("push_back appends and grows") {
    Vector<std::string> v;
    CHECK(v.empty());
    v.push_back("bid");
    v.push_back("ask");
    CHECK_EQ(v.size(), 2);
    CHECK_EQ(v[0], "bid");
    CHECK_EQ(v[1], "ask");
    CHECK(v.capacity() >= 2);
}

SAMPLE("push_back of an element of the same vector") {
    Vector<std::string> v;
    v.push_back("bid, and long enough to live on the heap");
    CHECK_EQ(v.size(), 1);
    for (int i = 0; i < 100; ++i) v.push_back(v[0]);
    CHECK_EQ(v.size(), 101);
    for (const auto& s : v) CHECK_EQ(s, "bid, and long enough to live on the heap");
}

SAMPLE("a throwing copy during growth leaves the vector unchanged") {
    {
        Vector<Risky> v;
        const Risky zero(0), extra(99);
        v.push_back(zero);
        CHECK_EQ(v.size(), 1);
        fill_to_capacity(v);
        const std::size_t size = v.size(), cap = v.capacity();
        const Risky* data = v.data();
        Risky::countdown = 1;  // the second copy throws
        CHECK_THROWS_AS(v.push_back(extra), std::runtime_error);
        Risky::countdown = -1;
        CHECK_EQ(v.size(), size);
        CHECK_EQ(v.capacity(), cap);
        CHECK_MSG(v.data() == data, "data() changed although push_back threw");
        for (std::size_t i = 0; i < size; ++i) CHECK_EQ(v[i].v, static_cast<int>(i));
        CHECK_EQ(Risky::live, static_cast<int>(size) + 2);
    }
    CHECK_EQ(Risky::live, 0);
}

TEST("a failure at any point of push_back, emplace_back or reserve is rolled back") {
    for (int op = 0; op < 3; ++op) {
        bool succeeded = false;
        for (int fail_at = 0; !succeeded; ++fail_at) {
            CHECK_MSG(fail_at < 200, "the operation keeps copying: far more copies than elements");
            {
                Vector<Risky> v;
                fill(v, 5);
                fill_to_capacity(v);
                const std::size_t size = v.size(), cap = v.capacity();
                const Risky* data = v.data();
                const Risky extra(99);
                Risky::countdown = fail_at;
                try {
                    if (op == 0) v.push_back(extra);
                    if (op == 1) v.emplace_back(extra);
                    if (op == 2) v.reserve(cap + 1);
                    succeeded = true;
                } catch (const std::runtime_error&) {}
                Risky::countdown = -1;
                if (!succeeded) {
                    CHECK_EQ(v.size(), size);
                    CHECK_EQ(v.capacity(), cap);
                    CHECK_MSG(v.data() == data, "data() changed although the operation threw");
                }
                for (std::size_t i = 0; i < size; ++i) CHECK_EQ(v[i].v, static_cast<int>(i));
                CHECK_EQ(Risky::live, static_cast<int>(v.size()) + 1);
            }
            CHECK_EQ(Risky::live, 0);
        }
    }
}

TEST("a throwing push_back with spare capacity changes nothing") {
    Vector<Safe> v;
    v.reserve(10);
    for (int i = 0; i < 3; ++i) v.emplace_back(i);
    const Safe extra(7);
    Safe::countdown = 0;
    CHECK_THROWS_AS(v.push_back(extra), std::runtime_error);
    Safe::countdown = -1;
    CHECK_EQ(v.size(), 3);
    CHECK_EQ(Safe::live, 4);
}

TEST("growth moves when the move is noexcept, and copies when it may throw") {
    Vector<Safe> a;
    fill(a, 8);
    Safe::copies = Safe::moves = 0;
    a.reserve(a.capacity() + 1);
    CHECK_EQ(Safe::copies, 0);
    CHECK_EQ(Safe::moves, 8);

    Vector<Risky> b;
    fill(b, 8);
    Risky::copies = Risky::moves = 0;
    b.reserve(b.capacity() + 1);
    CHECK_EQ(Risky::copies, 8);
    CHECK_EQ(Risky::moves, 0);
}

struct MoveOnlyMayThrow {
    std::unique_ptr<int> p;
    explicit MoveOnlyMayThrow(int x) : p(std::make_unique<int>(x)) {}
    MoveOnlyMayThrow(MoveOnlyMayThrow&& o) noexcept(false) : p(std::move(o.p)) {}
};

TEST("move-only types") {
    Vector<std::unique_ptr<int>> v;
    for (int i = 0; i < 50; ++i) v.push_back(std::make_unique<int>(i));
    CHECK_EQ(v.size(), 50);
    for (int i = 0; i < 50; ++i) CHECK_EQ(*v[static_cast<std::size_t>(i)], i);

    Vector<MoveOnlyMayThrow> w;
    for (int i = 0; i < 50; ++i) w.emplace_back(i);
    CHECK_EQ(w.size(), 50);
    for (int i = 0; i < 50; ++i) CHECK_EQ(*w[static_cast<std::size_t>(i)].p, i);
}

TEST("aliasing arguments when the vector is full") {
    const std::string text = "a string that is too long for the small-string buffer";
    for (int op = 0; op < 3; ++op) {
        Vector<std::string> v;
        v.push_back(text);
        CHECK_EQ(v.size(), 1);
        while (v.size() < v.capacity()) v.push_back("x");
        const std::size_t n = v.size();
        if (op == 0) v.push_back(v[0]);
        if (op == 1) v.push_back(std::move(v[0]));
        if (op == 2) v.emplace_back(v[0]);
        CHECK_EQ(v.size(), n + 1);
        CHECK_EQ(v[n], text);
        if (op != 1) CHECK_EQ(v[0], text);
    }
}

TEST("spare capacity holds no objects, and every object is destroyed once") {
    {
        Vector<Safe> v;
        v.reserve(100);
        CHECK(v.capacity() >= 100);
        CHECK_EQ(Safe::live, 0);
        for (int i = 0; i < 10; ++i) CHECK_EQ(v.emplace_back(i).v, i);
        CHECK_EQ(Safe::live, 10);
        v.pop_back();
        CHECK_EQ(v.size(), 9);
        CHECK_EQ(Safe::live, 9);
        const auto cap = v.capacity();
        v.clear();
        CHECK_EQ(Safe::live, 0);
        CHECK_EQ(v.size(), 0);
        CHECK_EQ(v.capacity(), cap);
        v.emplace_back(1);
    }
    CHECK_EQ(Safe::live, 0);
}

TEST("growth is amortised") {
    Vector<int> v;
    const auto before = jh::alloc_count();
    for (int i = 0; i < 100'000; ++i) v.push_back(i);
    const auto allocs = jh::alloc_count() - before;
    CHECK_EQ(v.size(), 100'000);
    CHECK_MSG(allocs <= 40, "100,000 push_backs made " + std::to_string(allocs) + " allocations (limit 40)");
    for (int i = 0; i < 100'000; ++i) CHECK_EQ(v[static_cast<std::size_t>(i)], i);
}

TEST("reserve prevents reallocation, and never shrinks") {
    Vector<int> v;
    v.reserve(1000);
    const auto cap = v.capacity();
    CHECK(cap >= 1000);
    const auto before = jh::alloc_count();
    const int* data = v.data();
    for (int i = 0; i < 1000; ++i) v.push_back(i);
    v.reserve(5);
    v.reserve(0);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(v.capacity(), cap);
    CHECK_MSG(v.data() == data, "the buffer moved although the capacity was reserved");
}

TEST("copies are independent, and a failed copy leaks nothing") {
    {
        Vector<Risky> a;
        fill(a, 5);
        Vector<Risky> b(a);
        CHECK_EQ(b.size(), 5);
        b[0].v = 100;
        CHECK_EQ(a[0].v, 0);

        Risky::countdown = 3;
        CHECK_THROWS_AS(Vector<Risky>(a), std::runtime_error);
        Risky::countdown = -1;
        CHECK_EQ(Risky::live, 10);

        // Copy assignment has the strong guarantee, whether or not the buffer could be reused.
        for (int n : {2, 5, 9}) {
            Vector<Risky> c;
            fill(c, n);
            for (auto& e : c) e.v += 50;
            const Risky* data = c.data();
            Risky::countdown = 3;
            CHECK_THROWS_AS(c = a, std::runtime_error);
            Risky::countdown = -1;
            CHECK_EQ(c.size(), n);
            CHECK_MSG(c.data() == data, "data() changed although copy assignment threw");
            for (int i = 0; i < n; ++i) CHECK_EQ(c[static_cast<std::size_t>(i)].v, 50 + i);
            c = a;
            CHECK_EQ(c.size(), 5);
            for (int i = 0; i < 5; ++i) CHECK_EQ(c[static_cast<std::size_t>(i)].v, i);
        }
        auto& self = a;
        a = self;
        CHECK_EQ(a.size(), 5);
        for (int i = 0; i < 5; ++i) CHECK_EQ(a[static_cast<std::size_t>(i)].v, i);
    }
    CHECK_EQ(Risky::live, 0);

    const Vector<int> empty;
    const Vector<int> copy(empty);
    CHECK(copy.empty());
    CHECK(copy.begin() == copy.end());
}

TEST("moves take over the buffer and are noexcept") {
    CHECK((std::is_nothrow_move_constructible_v<Vector<Risky>>));
    CHECK((std::is_nothrow_move_assignable_v<Vector<Risky>>));
    {
        Vector<Risky> a;
        fill(a, 5);
        Risky::copies = Risky::moves = 0;
        const Risky* data = a.data();
        Vector<Risky> b(std::move(a));
        CHECK_MSG(b.data() == data, "the move constructor didn't take over the buffer");
        CHECK_EQ(b.size(), 5);
        CHECK_EQ(a.size(), 0);
        Vector<Risky> c;
        fill(c, 3);
        c = std::move(b);
        CHECK_MSG(c.data() == data, "move assignment didn't take over the buffer");
        CHECK_EQ(c.size(), 5);
        CHECK_EQ(b.size(), 0);
        CHECK_EQ(Risky::copies + Risky::moves, 0);
        a.emplace_back(1);  // a moved-from vector is empty and usable
        CHECK_EQ(a.size(), 1);
        CHECK_EQ(a[0].v, 1);
    }
    CHECK_EQ(Risky::live, 0);
}

struct alignas(1024) Block { int x; };

TEST("over-aligned types") {
    Vector<Block> vs[8];
    for (std::size_t n = 0; n < 8; ++n) {
        auto& v = vs[n];
        v.reserve(n);
        for (int i = 0; i < 9; ++i) {
            v.push_back(Block{i});
            CHECK_EQ(reinterpret_cast<std::uintptr_t>(v.data()) % 1024, 0);
        }
        CHECK_EQ(v.size(), 9);
        CHECK_EQ(v[8].x, 8);
    }
}
