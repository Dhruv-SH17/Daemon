#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

static Samples make(std::initializer_list<double> xs) {
    Samples s(xs.size());
    std::copy(xs.begin(), xs.end(), s.data());
    return s;
}

SAMPLE("a copy is independent") {
    Samples a(3);
    a[0] = 1.5;
    Samples b = a;
    CHECK_EQ(b.size(), 3);
    CHECK_EQ(b[0], 1.5);
    CHECK(b.data() != a.data());
    b[0] = 9;
    CHECK_EQ(a[0], 1.5);
}

SAMPLE("a move takes the array") {
    Samples a = make({1, 2, 3});
    const double* p = a.data();
    const auto before = jh::alloc_count();
    Samples c = std::move(a);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK(c.data() == p);
    CHECK_EQ(c.size(), 3);
    CHECK_EQ(a.size(), 0);
}

TEST("copy assignment replaces the old array") {
    Samples a = make({1, 2, 3}), b = make({7});
    b = a;
    CHECK_EQ(b.size(), 3);
    CHECK_EQ(b[2], 3);
    b[2] = 0;
    CHECK_EQ(a[2], 3);
}

TEST("move assignment allocates nothing and leaks nothing") {
    Samples a = make({1, 2, 3}), b = make({7, 8});
    const double* p = a.data();
    const auto before = jh::alloc_count();
    b = std::move(a);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK(b.data() == p);
    CHECK_EQ(b.size(), 3);
    CHECK_EQ(a.size(), 0);
}

TEST("self-assignment keeps the contents") {
    Samples a = make({1, 2, 3});
    Samples& same = a;
    a = same;
    CHECK_EQ(a.size(), 3);
    CHECK_EQ(a[1], 2);
    a = std::move(same);
    CHECK_EQ(a.size(), 3);
    CHECK_EQ(a[1], 2);
}

TEST("a moved-from object can be used again") {
    Samples a = make({1, 2});
    Samples b = std::move(a);
    Samples c = a;
    CHECK_EQ(c.size(), 0);
    a = b;
    CHECK_EQ(a.size(), 2);
    CHECK_EQ(a[1], 2);
}

// Replaces the stored size, so that copying the object must fail to allocate.
static bool fake_size(Samples& s, std::size_t from, std::size_t to) {
    auto* bytes = reinterpret_cast<unsigned char*>(&s);
    for (std::size_t i = 0; i + sizeof from <= sizeof s; i += sizeof from) {
        if (std::memcmp(bytes + i, &from, sizeof from) != 0) continue;
        std::memcpy(bytes + i, &to, sizeof to);
        return true;
    }
    return false;
}

TEST("a failed copy assignment changes nothing") {
    Samples a = make({1, 2});
    Samples big(5);
    const std::size_t huge = std::size_t(-1) / 4;
    if (!fake_size(big, 5, huge)) return;  // the size isn't stored as a plain member
    bool threw = false;
    try { a = big; } catch (const std::bad_alloc&) { threw = true; }
    fake_size(big, huge, 5);
    CHECK(threw);
    CHECK_EQ(a.size(), 2);
    CHECK_EQ(a[0], 1);
    CHECK_EQ(a[1], 2);
}

TEST("moves are noexcept") {
    CHECK(std::is_nothrow_move_constructible_v<Samples>);
    CHECK(std::is_nothrow_move_assignable_v<Samples>);
}
