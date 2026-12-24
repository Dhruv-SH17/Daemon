#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <stdexcept>

struct Tracked {
    static inline int live = 0;
    int value;
    explicit Tracked(int v) : value(v) {
        if (v < 0) throw std::invalid_argument("negative");
        ++live;
    }
    ~Tracked() { --live; }
};

SAMPLE("copies share the object") {
    Rc<std::string> a = make_rc<std::string>(3, 'x');
    CHECK(a.get() != nullptr);
    Rc<std::string> b = a;
    CHECK_EQ(*b, std::string("xxx"));
    CHECK_EQ(a.use_count(), 2);
    b->push_back('y');
    CHECK_EQ(*a, std::string("xxxy"));
}

SAMPLE("one allocation, one free") {
    const auto allocs = jh::alloc_count(), frees = jh::free_count();
    {
        auto a = make_rc<Tracked>(5);
        CHECK_EQ(jh::alloc_count() - allocs, 1);
        CHECK(a.get() != nullptr);
        CHECK_EQ(a->value, 5);
        auto b = a;
        auto c = std::move(b);
        CHECK_EQ(jh::alloc_count() - allocs, 1);
        CHECK_EQ(a.use_count(), 2);
        CHECK_EQ(b.use_count(), 0);
        CHECK_EQ(c->value, 5);
        CHECK(b.get() == nullptr);
        CHECK_EQ(Tracked::live, 1);
    }
    CHECK_EQ(Tracked::live, 0);
    CHECK_EQ(jh::free_count() - frees, 1);
}

TEST("assignment drops the old object") {
    auto a = make_rc<Tracked>(1), b = make_rc<Tracked>(2);
    CHECK_EQ(Tracked::live, 2);
    a = b;
    CHECK_EQ(Tracked::live, 1);
    CHECK_EQ(a->value, 2);
    a = Rc<Tracked>();
    CHECK_EQ(b.use_count(), 1);
}

TEST("self-assignment changes nothing") {
    auto a = make_rc<Tracked>(1);
    CHECK_EQ(a.use_count(), 1);
    auto& same = a;
    a = same;
    CHECK_EQ(a.use_count(), 1);
    CHECK_EQ(a->value, 1);
    a = std::move(same);
    CHECK_EQ(a.use_count(), 1);
    CHECK_EQ(a->value, 1);
}

TEST("a throwing constructor leaks nothing") {
    CHECK_THROWS_AS(make_rc<Tracked>(-1), std::invalid_argument);
    CHECK_EQ(Tracked::live, 0);
}

struct alignas(64) Wide { char c = 'w'; };

TEST("over-aligned objects") {
    auto a = make_rc<Wide>();
    CHECK(a.get() != nullptr);
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(a.get()) % 64, 0);
}

TEST("arguments are forwarded") {
    std::string body(100, 'b');
    const auto before = jh::alloc_count();
    auto a = make_rc<std::string>(std::move(body));
    CHECK_EQ(jh::alloc_count() - before, 1);
    CHECK_EQ(a->size(), 100);
}

TEST("no bigger than a raw pointer") {
    CHECK_EQ(sizeof(Rc<int>), sizeof(void*));
    CHECK_EQ(make_rc<int>(4).use_count(), 1);
}
