#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

static const std::string kLong(100, 'x');  // too long to be stored inside the string object

SAMPLE("strings are moved in") {
    std::string body = kLong;
    const auto before = jh::alloc_count();
    Note a(std::move(body));
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(a.text(), kLong);
}

SAMPLE("moving a note allocates nothing") {
    Note a(kLong);
    a.add_tag(kLong);
    const auto before = jh::alloc_count();
    Note b = std::move(a);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(b.text(), kLong);
    CHECK_EQ(b.tags().size(), 1);
    CHECK(a.text().empty());
    CHECK(a.tags().empty());
}

TEST("move assignment allocates nothing") {
    Note a(kLong), b("old");
    a.add_tag(kLong);
    const auto before = jh::alloc_count();
    b = std::move(a);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(b.text(), kLong);
    CHECK_EQ(b.tags().size(), 1);
    CHECK(a.tags().empty());
}

TEST("add_tag moves the tag in") {
    Note a("fill");
    std::string tag = kLong;
    const auto before = jh::alloc_count();
    a.add_tag(std::move(tag));
    CHECK_EQ(jh::alloc_count() - before, 1);  // the tags vector's own array
    CHECK_EQ(a.tags()[0], kLong);
}

TEST("a growing vector moves its notes") {
    std::vector<Note> v;
    v.reserve(4);
    for (int i = 0; i < 4; ++i) v.emplace_back(kLong);
    const auto before = jh::alloc_count();
    v.reserve(100);
    CHECK_EQ(jh::alloc_count() - before, 1);
    CHECK_EQ(v[3].text(), kLong);
}

TEST("moves are noexcept") {
    CHECK(std::is_nothrow_move_constructible_v<Note>);
    CHECK(std::is_nothrow_move_assignable_v<Note>);
}

TEST("copies are independent") {
    Note a("one");
    a.add_tag("x");
    Note b = a;
    b.add_tag("y");
    CHECK_EQ(a.tags().size(), 1);
    CHECK_EQ(b.tags().size(), 2);
    a = b;
    CHECK_EQ(a.tags().size(), 2);
    CHECK_EQ(b.text(), std::string("one"));
}
