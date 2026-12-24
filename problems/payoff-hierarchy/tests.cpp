#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

SAMPLE("call and put payoffs") {
    PayoffValue call = Call(100), put = Put(100);
    CHECK_EQ(call(120), 20.0);
    CHECK_EQ(call(100), 0.0);
    CHECK_EQ(call(90), 0.0);
    CHECK_EQ(put(120), 0.0);
    CHECK_EQ(put(90), 10.0);
}

SAMPLE("a bull spread is long one call and short another") {
    PayoffValue bull = Spread(Call(100), Call(110));
    CHECK_EQ(bull(90), 0.0);
    CHECK_EQ(bull(105), 5.0);
    CHECK_EQ(bull(150), 10.0);
}

SAMPLE("a copy is unaffected when the original changes") {
    PayoffValue bull = Spread(Call(100), Call(110));
    PayoffValue copy = bull;
    bull = Digital(100, 1);
    CHECK_EQ(bull(150), 1.0);
    CHECK_EQ(copy(150), 10.0);
}

TEST("a digital pays from the strike upwards") {
    const Digital d(50, 7.5);
    CHECK_EQ(d(49.99), 0.0);
    CHECK_EQ(d(50), 7.5);
    CHECK_EQ(d(1000), 7.5);
}

TEST("clone keeps the concrete type and its data") {
    auto check = [](const Payoff& p, auto tag) {
        std::unique_ptr<Payoff> c = p.clone();
        CHECK_MSG(c != nullptr, "clone() returned null");
        CHECK_MSG(c.get() != &p, "clone() returned the same object");
        CHECK_MSG(dynamic_cast<typename decltype(tag)::type*>(c.get()) != nullptr, "clone() changed the concrete type");
        for (double s = 60; s <= 140; s += 5) CHECK_EQ((*c)(s), p(s));
    };
    check(Call(100), std::type_identity<Call>{});
    check(Put(95), std::type_identity<Put>{});
    check(Digital(105, 3), std::type_identity<Digital>{});
    check(Spread(Put(100), Digital(80, 2)), std::type_identity<Spread>{});
}

TEST("the base class has a virtual destructor") {
    CHECK(std::has_virtual_destructor_v<Payoff>);
}

TEST("assigning through a base reference doesn't compile") {
    CHECK(!std::is_copy_assignable_v<Payoff>);
    CHECK(std::is_copy_constructible_v<Call>);
    CHECK(std::is_copy_constructible_v<Put>);
    CHECK(std::is_copy_constructible_v<Digital>);
    CHECK(std::is_copy_constructible_v<Spread>);
}

TEST("spreads nest: a butterfly") {
    PayoffValue fly = Spread(Spread(Call(90), Call(100)), Spread(Call(100), Call(110)));
    CHECK_EQ(fly(85), 0.0);
    CHECK_EQ(fly(95), 5.0);
    CHECK_EQ(fly(100), 10.0);
    CHECK_EQ(fly(105), 5.0);
    CHECK_EQ(fly(120), 0.0);
}

TEST("a spread outlives the legs it was built from") {
    std::unique_ptr<Payoff> spread;
    {
        auto a = std::make_unique<Put>(100);
        auto b = std::make_unique<Put>(90);
        spread = std::make_unique<Spread>(*a, *b);
    }
    CHECK_EQ((*spread)(95), 5.0);
    CHECK_EQ((*spread)(50), 10.0);
}

// Counts live objects and clones, and owns heap memory so that a skipped destructor leaks.
struct Tracked : Payoff {
    static inline int live = 0, clones = 0;
    static inline bool throw_on_clone = false;
    std::unique_ptr<double> level;

    explicit Tracked(double l) : level(std::make_unique<double>(l)) { ++live; }
    Tracked(const Tracked& o) : Payoff(o), level(std::make_unique<double>(*o.level)) { ++live; }
    ~Tracked() { --live; }
    double operator()(double) const override { return *level; }
    std::unique_ptr<Payoff> clone() const override {
        if (throw_on_clone) throw std::runtime_error("clone failed");
        ++clones;
        return std::make_unique<Tracked>(*this);
    }
};

TEST("each PayoffValue owns exactly one payoff, and frees it") {
    {
        PayoffValue a = Tracked(1);
        CHECK_EQ(Tracked::live, 1);
        PayoffValue b = a;
        CHECK_EQ(Tracked::live, 2);
        PayoffValue c = Tracked(3);
        CHECK_EQ(Tracked::live, 3);
        c = a;
        CHECK_EQ(Tracked::live, 3);
        CHECK_EQ(c(0), 1.0);
        a = Call(5);
        CHECK_EQ(Tracked::live, 2);
        CHECK_EQ(b(0), 1.0);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("copying a spread copies both legs") {
    {
        auto s = std::make_unique<Spread>(Tracked(5), Tracked(2));
        CHECK_EQ(Tracked::live, 2);
        std::unique_ptr<Payoff> c = s->clone();
        CHECK_EQ(Tracked::live, 4);
        s.reset();
        CHECK_EQ(Tracked::live, 2);
        CHECK_EQ((*c)(0), 3.0);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("self-assignment is safe") {
    PayoffValue a = Spread(Tracked(5), Tracked(2));
    const PayoffValue& alias = a;
    a = alias;
    CHECK_EQ(a(0), 3.0);
    CHECK_EQ(Tracked::live, 2);
}

TEST("a throwing clone leaves the target of an assignment unchanged") {
    PayoffValue a = Call(100);
    PayoffValue b = Tracked(9);
    Tracked::throw_on_clone = true;
    CHECK_THROWS_AS(a = b, std::runtime_error);
    CHECK_EQ(a(130), 30.0);
    CHECK_EQ(b(0), 9.0);
}

TEST("moving never clones") {
    CHECK(std::is_nothrow_move_constructible_v<PayoffValue>);
    CHECK(std::is_nothrow_move_assignable_v<PayoffValue>);
    PayoffValue a = Tracked(4);
    const int before = Tracked::clones;
    PayoffValue b = std::move(a);
    CHECK_EQ(b(0), 4.0);
    PayoffValue c = Call(1);
    c = std::move(b);
    CHECK_EQ(c(0), 4.0);
    CHECK_EQ(Tracked::clones, before);
    CHECK_EQ(Tracked::live, 1);
    a = c;  // a moved-from object can be assigned to
    CHECK_EQ(a(0), 4.0);
}

TEST("a vector of mixed payoffs") {
    std::vector<PayoffValue> book;
    for (int i = 0; i < 50; ++i) {
        book.push_back(Call(i));
        book.push_back(Put(i));
        book.push_back(Tracked(1));
    }
    const std::vector<PayoffValue> copy = book;
    book.clear();
    CHECK_EQ(Tracked::live, 50);
    double total = 0;
    for (const auto& p : copy) total += p(20);
    // Calls: 20 + 19 + ... + 1. Puts: 1 + 2 + ... + 29. Tracked: 50.
    CHECK_EQ(total, 210.0 + 435.0 + 50.0);
}
