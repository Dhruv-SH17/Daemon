#include "solution.hpp"
#include "harness.hpp"
#include <type_traits>
#include <utility>
#include <vector>

static int g_live = 0;
struct Base {
    Base() { ++g_live; }
    Base(const Base&) = delete;
    virtual ~Base() { --g_live; }
    virtual int id() const { return 1; }
};
struct Derived : Base {
    int id() const override { return 2; }
};

struct Counting {
    int* calls = nullptr;
    int* nulls = nullptr;
    void operator()(int* p) const noexcept {
        if (calls) ++*calls;
        if (!p && nulls) ++*nulls;
        delete p;
    }
};

SAMPLE("owns an object and deletes it once") {
    {
        UniquePtr<Base> p(new Base);
        CHECK(static_cast<bool>(p));
        CHECK_EQ(p->id(), 1);
        CHECK_EQ((*p).id(), 1);
        CHECK_EQ(g_live, 1);
    }
    CHECK_EQ(g_live, 0);
}

SAMPLE("converts from a derived class, and nullptr deletes") {
    UniquePtr<Derived> d(new Derived);
    UniquePtr<Base> b = std::move(d);
    CHECK(d.get() == nullptr);
    CHECK(b.get() != nullptr);
    CHECK_EQ(g_live, 1);
    CHECK_EQ(b->id(), 2);
    b = nullptr;
    CHECK(b.get() == nullptr);
    CHECK_EQ(g_live, 0);
}

SAMPLE("an empty deleter takes no space") {
    CHECK_EQ(sizeof(UniquePtr<int>), sizeof(int*));
}

struct FinalDeleter final {
    void operator()(int* p) const noexcept { delete p; }
};

TEST("a final deleter or a captureless lambda takes no space either") {
    CHECK_EQ((sizeof(UniquePtr<int, FinalDeleter>)), sizeof(int*));
    auto del = [](int* p) noexcept { delete p; };
    CHECK_EQ((sizeof(UniquePtr<int, decltype(del)>)), sizeof(int*));
    UniquePtr<int, decltype(del)> a(new int(4)), b(new int(5));
    a = std::move(b);
    CHECK(a.get() != nullptr);
    CHECK_EQ(*a, 5);
}

TEST("copying is disabled, and the moves are noexcept") {
    using P = UniquePtr<int>;
    CHECK(!std::is_copy_constructible_v<P>);
    CHECK(!std::is_copy_assignable_v<P>);
    CHECK(std::is_nothrow_move_constructible_v<P>);
    CHECK(std::is_nothrow_move_assignable_v<P>);
    CHECK(std::is_nothrow_constructible_v<UniquePtr<Base>, UniquePtr<Derived>>);
    CHECK(!std::is_convertible_v<int*, P>);
}

TEST("incompatible conversions are ruled out") {
    CHECK(std::is_constructible_v<UniquePtr<Base>, UniquePtr<Derived>>);
    CHECK(std::is_constructible_v<UniquePtr<const int>, UniquePtr<int>>);
    CHECK(!std::is_constructible_v<UniquePtr<Derived>, UniquePtr<Base>>);
    CHECK(!std::is_constructible_v<UniquePtr<int>, UniquePtr<Base>>);
    CHECK(!std::is_constructible_v<UniquePtr<int>, UniquePtr<const int>>);
    // The pointers match here, but the deleters don't.
    CHECK(!std::is_constructible_v<UniquePtr<int, FinalDeleter>, UniquePtr<int, Counting>>);
}

TEST("the deleter is never called with null") {
    int calls = 0, nulls = 0;
    {
        UniquePtr<int, Counting> a(nullptr, Counting{&calls, &nulls});
        a.reset();
        UniquePtr<int, Counting> b = std::move(a);
        a = std::move(b);
    }
    CHECK_EQ(nulls, 0);
    CHECK_EQ(calls, 0);
}

TEST("move construction carries the deleter") {
    int calls = 0;
    {
        UniquePtr<int, Counting> a(new int(7), Counting{&calls});
        UniquePtr<int, Counting> b = std::move(a);
        CHECK(a.get() == nullptr);
        CHECK(b.get() != nullptr);
        CHECK_EQ(*b, 7);
        CHECK_MSG(b.get_deleter().calls == &calls, "the deleter was not moved along with the pointer");
        CHECK_EQ(calls, 0);
    }
    CHECK_EQ(calls, 1);
}

TEST("move assignment uses the old deleter for the old object") {
    int first = 0, second = 0;
    {
        UniquePtr<int, Counting> a(new int(1), Counting{&first});
        UniquePtr<int, Counting> b(new int(2), Counting{&second});
        a = std::move(b);
        CHECK_EQ(first, 1);
        CHECK_EQ(second, 0);
        CHECK(a.get() != nullptr);
        CHECK_EQ(*a, 2);
        CHECK(b.get() == nullptr);
    }
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 1);
}

TEST("self-move changes nothing") {
    int calls = 0;
    {
        UniquePtr<int, Counting> a(new int(3), Counting{&calls});
        auto& alias = a;
        a = std::move(alias);
        CHECK_EQ(calls, 0);
        CHECK(a.get() != nullptr);
        CHECK_EQ(*a, 3);
    }
    CHECK_EQ(calls, 1);
}

struct Watcher;
using Watched = UniquePtr<int, Watcher>;
struct Watcher {
    Watched** owner = nullptr;
    int** seen = nullptr;
    void operator()(int* p) const noexcept;
};
void Watcher::operator()(int* p) const noexcept {
    if (owner && *owner) *seen = (*owner)->get();
    delete p;
}

TEST("reset stores the new pointer before deleting the old object") {
    Watched* owner = nullptr;
    int* seen = nullptr;
    Watched p(new int(1), Watcher{&owner, &seen});
    owner = &p;
    int* next = new int(2);
    p.reset(next);
    owner = nullptr;
    CHECK(p.get() == next);
    CHECK_MSG(seen == next, "during reset(p), the deleter called get() and didn't see p");
}

struct Session {
    UniquePtr<Session>* owner;
    int* destroyed;
    ~Session() {
        if (++*destroyed == 1) owner->reset();  // reaches back to the pointer that owned it
    }
};

TEST("a destructor may reset the pointer that owned it") {
    int destroyed = 0;
    UniquePtr<Session> p;
    p.reset(new Session{&p, &destroyed});
    p.reset();
    CHECK_EQ(destroyed, 1);
    CHECK(p.get() == nullptr);
}

TEST("release gives up ownership") {
    int calls = 0;
    int* raw = nullptr;
    {
        UniquePtr<int, Counting> a(new int(9), Counting{&calls});
        raw = a.release();
        CHECK(a.get() == nullptr);
        CHECK(a.release() == nullptr);
    }
    CHECK_EQ(calls, 0);
    CHECK(raw != nullptr);
    CHECK_EQ(*raw, 9);
    delete raw;
}

TEST("swap exchanges pointers and deleters") {
    int first = 0, second = 0;
    UniquePtr<int, Counting> a(new int(1), Counting{&first});
    {
        UniquePtr<int, Counting> b(new int(2), Counting{&second});
        a.swap(b);
        CHECK(a.get() != nullptr && b.get() != nullptr);
        CHECK_EQ(*a, 2);
        CHECK_EQ(*b, 1);
    }
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 0);
}

static int g_fn_calls = 0;
static void delete_int(int* p) { ++g_fn_calls; delete p; }

TEST("a function pointer works as the deleter") {
    {
        UniquePtr<int, void (*)(int*)> a(new int(1), &delete_int);
        auto b = std::move(a);
        b.reset(new int(2));
        CHECK_EQ(g_fn_calls, 1);
    }
    CHECK_EQ(g_fn_calls, 2);
}

TEST("works in a growing vector") {
    {
        std::vector<UniquePtr<Base>> v;
        for (int i = 0; i < 50; ++i) v.push_back(UniquePtr<Derived>(new Derived));
        CHECK_EQ(g_live, 50);
        for (const auto& p : v) CHECK_EQ(p->id(), 2);
    }
    CHECK_EQ(g_live, 0);
}
