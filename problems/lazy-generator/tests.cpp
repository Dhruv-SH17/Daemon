#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <ranges>
#include <stdexcept>

static Generator<long> ladder(long best, long tick) {
    for (long p = best;; p -= tick) co_yield p;
}
static Generator<int> logged(std::string& log, int n) {
    struct Note {
        std::string& log;
        ~Note() { log += '~'; }
    } note{log};
    log += '<';
    for (int i = 1; i <= n; ++i) {
        co_yield i;
        log += std::to_string(i);
    }
    log += '>';
}

SAMPLE("the example") {
    std::vector<long> got;
    for (long p : ladder(100, 5)) {
        if (p < 90) break;
        got.push_back(p);
    }
    CHECK_EQ(got, (std::vector<long>{100, 95, 90}));
}

SAMPLE("runs only as far as it's asked to") {
    std::string log;
    auto g = logged(log, 2);
    CHECK_EQ(log, "");
    auto it = g.begin();
    CHECK_EQ(log, "<");
    CHECK_EQ(*it, 1);
    CHECK_EQ(*it, 1);
    ++it;
    CHECK_EQ(log, "<1");
    CHECK_EQ(*it, 2);
    CHECK(it != g.end());
    ++it;
    CHECK_EQ(log, "<12>~");
    CHECK(it == g.end());
}

TEST("no values") {
    std::string log;
    int n = 0;
    for (int x : logged(log, 0)) n += x;
    CHECK_EQ(n, 0);
    CHECK_EQ(log, "<>~");
}

TEST("destroyed halfway, and before it starts") {
    std::string log;
    {
        auto g = logged(log, 5);
        auto it = g.begin();
        ++it;
    }
    CHECK_EQ(log, "<1~");
    log.clear();
    { auto g = logged(log, 5); }
    CHECK_EQ(log, "");
}

struct Pinned {  // can't be copied, moved or default constructed
    explicit Pinned(int v) : v(v) {}
    Pinned(const Pinned&) = delete;
    Pinned& operator=(const Pinned&) = delete;
    int v;
};
static Generator<Pinned> pinned(const Pinned*& where) {
    Pinned a(1);
    where = &a;
    co_yield a;
    co_yield Pinned(2);
}
TEST("never copies or moves a value") {
    const Pinned* where = nullptr;
    auto g = pinned(where);
    auto it = g.begin();
    CHECK_MSG(&*it == where, "the item should be the yielded object itself");
    ++it;
    CHECK_EQ((*it).v, 2);
    ++it;
    CHECK(it == g.end());
}

static Generator<std::string> strings() {
    co_yield std::string("a temporary that is too long for the small buffer");
    std::string s = "a named string that is too long for the small buffer";
    co_yield s;
    co_yield "converted from a literal, which makes a temporary";
}
TEST("temporaries live until the next step") {
    std::vector<std::string> got;
    for (const std::string& s : strings()) got.push_back(s);
    CHECK_EQ(got.size(), 3u);
    CHECK_EQ(got[0], "a temporary that is too long for the small buffer");
    CHECK_EQ(got[2], "converted from a literal, which makes a temporary");
}

static Generator<int> fails_after(int n) {
    for (int i = 0; i < n; ++i) co_yield i;
    throw std::runtime_error("bad message");
}
TEST("an exception before the first value comes out of begin") {
    auto g = fails_after(0);
    CHECK_THROWS_AS(g.begin(), std::runtime_error);
}
TEST("an exception later comes out of ++") {
    auto g = fails_after(2);
    auto it = g.begin();
    ++it;
    CHECK_EQ(*it, 1);
    CHECK_THROWS_AS(++it, std::runtime_error);
    CHECK(it == g.end());
}

TEST("moving keeps the coroutine and its iterators") {
    std::string log;
    auto a = logged(log, 3);
    auto it = a.begin();
    auto b = std::move(a);
    ++it;
    CHECK_EQ(*it, 2);
    CHECK(it != b.end());
    CHECK(!std::is_copy_constructible_v<Generator<int>>);
    CHECK(!std::is_copy_assignable_v<Generator<int>>);
}

TEST("move assignment frees the old coroutine") {
    std::string first, second;
    {
        auto a = logged(first, 3);
        auto b = logged(second, 3);
        (void)a.begin();
        auto it = b.begin();
        a = std::move(b);
        ++it;
        CHECK_EQ(*it, 2);
        CHECK(it != a.end());
    }
    CHECK_EQ(first, "<~");
    CHECK_EQ(second, "<1~");
}

TEST("works with views") {
    CHECK(std::ranges::input_range<Generator<long>>);
    CHECK(std::is_same_v<std::ranges::range_reference_t<Generator<long>>, const long&>);
    std::vector<long> got;
    for (long p : ladder(10, 1) | std::views::filter([](long p) { return p % 2 == 0; }) | std::views::take(3)) got.push_back(p);
    CHECK_EQ(got, (std::vector<long>{10, 8, 6}));
}

static Generator<long> merge(Generator<long> a, Generator<long> b) {
    auto i = a.begin();
    auto j = b.begin();
    while (i != a.end() && j != b.end()) {
        if (*i >= *j) { co_yield *i; ++i; }
        else { co_yield *j; ++j; }
    }
    for (; i != a.end(); ++i) co_yield *i;
    for (; j != b.end(); ++j) co_yield *j;
}
TEST("a generator that reads two others") {
    std::vector<long> got;
    for (long p : merge(ladder(100, 10), ladder(95, 10))) {
        got.push_back(p);
        if (got.size() == 5) break;
    }
    CHECK_EQ(got, (std::vector<long>{100, 95, 90, 85, 80}));
}

TEST("allocates only the frame") {
    const auto before = jh::alloc_count();
    long sum = 0;
    {
        auto g = ladder(1000, 1);
        for (long p : g) {
            if (p == 0) break;
            sum += p;
        }
    }
    const auto after = jh::alloc_count();
    CHECK_EQ(sum, 500500);
    CHECK_MSG(after - before <= 1, "expected at most one allocation, got " + std::to_string(after - before));
}
