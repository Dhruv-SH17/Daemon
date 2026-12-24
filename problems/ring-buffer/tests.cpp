#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstdint>
#include <deque>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>

SAMPLE("first in, first out, until it's full") {
    RingBuffer<int, 3> r;
    CHECK(r.empty());
    CHECK(r.try_emplace(1));
    CHECK(r.try_emplace(2));
    CHECK(r.try_emplace(3));
    CHECK(r.full());
    CHECK(!r.try_emplace(4));
    CHECK_EQ(r.size(), 3);
    CHECK_EQ(r.try_pop().value_or(-1), 1);
    CHECK_EQ(r.try_pop().value_or(-1), 2);
    CHECK_EQ(r.try_pop().value_or(-1), 3);
    CHECK(!r.try_pop().has_value());
}

SAMPLE("push_overwrite drops the oldest item when full") {
    RingBuffer<int, 3> r;
    CHECK(!r.push_overwrite(1));
    CHECK(!r.push_overwrite(2));
    CHECK(!r.push_overwrite(3));
    CHECK(r.push_overwrite(4));
    CHECK_EQ(r.size(), 3);
    CHECK_EQ(r[0], 2);
    CHECK_EQ(r[1], 3);
    CHECK_EQ(r[2], 4);
    CHECK_EQ(r.try_pop().value_or(-1), 2);
}

// Counts live objects, and has no default constructor and no assignment.
struct Tracked {
    static inline int live = 0, made = 0;
    explicit Tracked(int v) : value(v), self(this) { ++live, ++made; }
    Tracked(Tracked&& o) noexcept : value(o.value), self(this) {
        CHECK_MSG(o.self == &o, "moved from something that isn't a live object");
        ++live, ++made;
    }
    Tracked& operator=(Tracked&&) = delete;
    ~Tracked() {
        CHECK_MSG(self == this, "destroyed something that isn't a live object");
        self = nullptr;
        --live;
    }
    int value;
    Tracked* self;
};

TEST("an empty buffer constructs nothing") {
    {
        RingBuffer<Tracked, 8> r;
        CHECK_EQ(Tracked::made, 0);
        CHECK(r.try_emplace(1));
        CHECK_EQ(Tracked::made, 1);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("items are destroyed as soon as they leave") {
    {
        RingBuffer<Tracked, 3> r;
        for (int i = 0; i < 3; ++i) CHECK(r.try_emplace(i));
        CHECK_EQ(Tracked::live, 3);
        CHECK(!r.try_emplace(99));
        CHECK_EQ(Tracked::made, 3);
        {
            auto x = r.try_pop();
            CHECK(x.has_value());
            CHECK_EQ(x->value, 0);
        }
        CHECK_EQ(Tracked::live, 2);
        CHECK(!r.push_overwrite(Tracked(3)));
        CHECK_EQ(Tracked::live, 3);
        CHECK(r.push_overwrite(Tracked(4)));
        CHECK_EQ(Tracked::live, 3);
        CHECK_EQ(r[0].value, 2);
        r.clear();
        CHECK_EQ(Tracked::live, 0);
        CHECK(r.empty());
        CHECK(r.try_emplace(5));
        CHECK_EQ(r[0].value, 5);
        CHECK(r.try_emplace(6));
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("move-only items, and arguments survive a failed emplace") {
    RingBuffer<std::unique_ptr<int>, 2> r;
    CHECK(r.try_emplace(std::make_unique<int>(1)));
    CHECK(r.try_emplace(new int(2)));
    auto extra = std::make_unique<int>(3);
    CHECK(!r.try_emplace(std::move(extra)));
    CHECK_MSG(extra != nullptr, "a failed try_emplace moved from its argument");
    CHECK(r.push_overwrite(std::move(extra)));
    auto x = r.try_pop();
    CHECK(x.has_value() && *x != nullptr);
    CHECK_EQ(**x, 2);
    CHECK_EQ(*r[0], 3);
}

TEST("pushing an item that is already in the buffer") {
    RingBuffer<std::string, 2> r;
    const std::string a(100, 'a'), b(100, 'b');
    CHECK(r.try_emplace(a));
    CHECK(r.try_emplace(b));
    CHECK(r.push_overwrite(r[0]));
    CHECK_EQ(r[0], b);
    CHECK_EQ(r[1], a);
}

struct Throws {
    explicit Throws(int v) : value(std::to_string(v) + std::string(50, '.')) {
        if (v < 0) throw std::runtime_error("negative");
    }
    std::string value;
};

TEST("a throwing constructor leaves the buffer unchanged") {
    RingBuffer<Throws, 3> r;
    CHECK(r.try_emplace(1));
    CHECK(r.try_emplace(2));
    CHECK_THROWS_AS(r.try_emplace(-1), std::runtime_error);
    CHECK_EQ(r.size(), 2);
    CHECK(r.try_emplace(3));
    CHECK_EQ(r[0].value[0], '1');
    CHECK_EQ(r[1].value[0], '2');
    CHECK_EQ(r[2].value[0], '3');
}

struct alignas(64) Aligned {
    explicit Aligned(int v) : value(v) {}
    int value;
};

TEST("over-aligned items are aligned") {
    CHECK_MSG((alignof(RingBuffer<Aligned, 3>) >= 64), "the storage isn't aligned for T");
    RingBuffer<Aligned, 3> r;
    for (int i = 0; i < 5; ++i) r.push_overwrite(Aligned(i));
    CHECK_EQ(r.size(), 3);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(&r[i]) % 64, 0);
        CHECK_EQ(r[i].value, static_cast<int>(i) + 2);
    }
}

TEST("a capacity of one") {
    RingBuffer<std::string, 1> r;
    CHECK(!r.push_overwrite("first"));
    CHECK(r.push_overwrite("second"));
    CHECK(!r.try_emplace("third"));
    CHECK_EQ(r.try_pop().value_or(""), "second");
    CHECK(r.empty());
    CHECK(r.try_emplace(3, 'x'));
    CHECK_EQ(r[0], "xxx");
}

TEST("const access, and no copying") {
    using R = RingBuffer<int, 4>;
    CHECK(!std::is_copy_constructible_v<R>);
    CHECK(!std::is_copy_assignable_v<R>);
    R r;
    for (int i = 0; i < 6; ++i) r.push_overwrite(i);
    CHECK_EQ(r.size(), 4);
    const R& c = r;
    for (std::size_t i = 0; i < 4; ++i) CHECK_EQ(c[i], static_cast<int>(i) + 2);
    r[1] = 50;
    CHECK_EQ(c[1], 50);
}

TEST("never allocates") {
    const auto before = jh::alloc_count();
    RingBuffer<int, 1000> r;
    for (int i = 0; i < 5000; ++i) {
        r.push_overwrite(i);
        if (i % 3 == 0) CHECK(r.try_pop().has_value());
    }
    const auto after = jh::alloc_count();
    CHECK_EQ(after - before, 0);
}

template <std::size_t Capacity>
static void compare_with_deque(unsigned seed) {
    std::mt19937 rng(seed);
    RingBuffer<std::string, Capacity> r;
    std::deque<std::string> want;
    for (int step = 0; step < 5000; ++step) {
        const std::string s(rng() % 40, static_cast<char>('a' + rng() % 26));
        const auto op = rng() % 100;
        if (op < 40) {
            const bool room = want.size() < Capacity;
            CHECK_EQ(r.try_emplace(s), room);
            if (room) want.push_back(s);
        } else if (op < 60) {
            const bool drop = want.size() == Capacity;
            CHECK_EQ(r.push_overwrite(s), drop);
            if (drop) want.pop_front();
            want.push_back(s);
        } else if (op < 99) {
            const auto got = r.try_pop();
            CHECK_EQ(got.has_value(), !want.empty());
            if (got) {
                CHECK_EQ(*got, want.front());
                want.pop_front();
            }
        } else {
            r.clear();
            want.clear();
        }
        CHECK_EQ(r.size(), want.size());
        CHECK_EQ(r.empty(), want.empty());
        CHECK_EQ(r.full(), want.size() == Capacity);
        for (std::size_t i = 0; i < want.size(); ++i) CHECK_EQ(r[i], want[i]);
    }
}

TEST("random operations agree with std::deque") {
    compare_with_deque<1>(1);
    compare_with_deque<4>(2);
    compare_with_deque<7>(3);
}
