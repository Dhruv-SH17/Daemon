#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

SAMPLE("the class is one pointer") { CHECK_EQ(sizeof(Pricer), sizeof(void*)); }

SAMPLE("copies are deep") {
    Pricer a("mid");
    a.add_quote(10);
    Pricer b = a;
    b.add_quote(20);
    CHECK_EQ(a.average(), 10.0);
    CHECK_EQ(b.average(), 15.0);
    CHECK_EQ(b.model(), std::string("mid"));
}

TEST("copy assignment is deep, and safe with itself") {
    Pricer a("mid"), b("micro");
    a.add_quote(10);
    b = a;
    b.add_quote(30);
    CHECK_EQ(a.average(), 10.0);
    CHECK_EQ(b.average(), 20.0);
    CHECK_EQ(b.model(), std::string("mid"));
    Pricer& same = b;
    b = same;
    CHECK_EQ(b.average(), 20.0);
}

TEST("moves allocate nothing") {
    Pricer a("a model name that is too long to be stored inside the string"), c("other");
    a.add_quote(4);
    const auto before = jh::alloc_count();
    Pricer b = std::move(a);
    c = std::move(b);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(c.average(), 4.0);
    CHECK(std::is_nothrow_move_constructible_v<Pricer>);
    CHECK(std::is_nothrow_move_assignable_v<Pricer>);
}

TEST("a moved-from pricer can be assigned to") {
    Pricer a("one"), b("two");
    Pricer taken = std::move(a);
    a = b;
    CHECK_EQ(a.model(), std::string("two"));
    CHECK_EQ(taken.model(), std::string("one"));
}

TEST("no quotes") { CHECK_EQ(Pricer("mid").average(), 0.0); }
