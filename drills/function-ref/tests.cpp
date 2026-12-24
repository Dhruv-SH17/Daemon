#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

SAMPLE("calls a lambda") {
    int total = 0;
    auto add = [&](int qty) { total += qty; return total; };
    FunctionRef<int(int)> f = add;
    CHECK_EQ(f(100), 100);
    CHECK_EQ(f(50), 150);
    CHECK_EQ(total, 150);
}

SAMPLE("refers to the original") {
    struct Counter { int n = 0; void operator()() { ++n; } } counter;
    FunctionRef<void()> f = counter;
    f();
    f();
    CHECK_EQ(counter.n, 2);
}

static int apply_twice(FunctionRef<int(int)> f, int x) { return f(f(x)); }

TEST("a temporary lambda as an argument") {
    CHECK_EQ(apply_twice([](int x) { return x * 3; }, 2), 18);
}

TEST("a copy refers to the callable, not to the first reference") {
    auto one = [](int) { return 1; };
    auto two = [](int) { return 2; };
    FunctionRef<int(int)> a = one;
    FunctionRef<int(int)> b = a;  // a is a non-const lvalue
    a = FunctionRef<int(int)>(two);
    CHECK_EQ(a(0), 2);
    CHECK_EQ(b(0), 1);
}

TEST("const callables") {
    struct Which {
        int operator()() { return 1; }
        int operator()() const { return 2; }
    };
    Which w;
    const Which c;
    CHECK_EQ(FunctionRef<int()>(w)(), 1);
    CHECK_EQ(FunctionRef<int()>(c)(), 2);
}

TEST("move-only arguments and reference results") {
    auto unwrap = [](std::unique_ptr<int> p) { return *p; };
    FunctionRef<int(std::unique_ptr<int>)> f = unwrap;
    CHECK_EQ(f(std::make_unique<int>(5)), 5);
    int x = 1;
    auto ref = [&]() -> int& { return x; };
    FunctionRef<int&()> g = ref;
    g() = 7;
    CHECK_EQ(x, 7);
}

TEST("small, trivially copyable, and never allocates") {
    using F = FunctionRef<int(int)>;
    CHECK(sizeof(F) <= 2 * sizeof(void*));
    CHECK(std::is_trivially_copyable_v<F>);
    struct Big { char pad[500] = {}; int operator()(int x) { return x + pad[0]; } } big;
    const auto before = jh::alloc_count();
    F f = big;
    CHECK_EQ(f(3), 3);
    CHECK_EQ(jh::alloc_count() - before, 0);
}
