#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <list>
#include <memory>
#include <optional>
#include <random>
#include <utility>

namespace {
// The value for a key that must be present, or a clear failure.
template <class K, class V>
const V& must_peek(const LruCache<K, V>& c, K k) {
    const V* p = c.peek(k);
    CHECK_MSG(p != nullptr, "peek(" + jh::show(k) + ") returned nullptr for a key that should be cached");
    return *p;
}
}  // namespace

SAMPLE("a full cache evicts the least recently used key") {
    LruCache<std::string, int> c(2);
    CHECK(!c.put("VOD.L", 1).has_value());
    CHECK(!c.put("BP.L", 2).has_value());
    const int* p = c.get("VOD.L");
    CHECK(p != nullptr);
    CHECK_EQ(*p, 1);
    const auto evicted = c.put("AZN.L", 3);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, "BP.L");
    CHECK(c.get("BP.L") == nullptr);
    CHECK_EQ(c.size(), 2);
}

SAMPLE("peek doesn't refresh an entry") {
    LruCache<int, int> c(2);
    c.put(1, 10);
    c.put(2, 20);
    CHECK_EQ(must_peek(c, 1), 10);
    const auto evicted = c.put(3, 30);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, 1);
}

SAMPLE("overwriting refreshes the entry and evicts nothing") {
    LruCache<int, int> c(2);
    c.put(1, 10);
    c.put(2, 20);
    CHECK_MSG(!c.put(1, 11).has_value(), "overwriting a key in a full cache must not evict");
    CHECK_EQ(c.size(), 2);
    CHECK_EQ(must_peek(c, 1), 11);
    const auto evicted = c.put(3, 30);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, 2);
}

TEST("an empty cache") {
    LruCache<int, int> c(3);
    CHECK_EQ(c.size(), 0);
    CHECK(c.get(1) == nullptr);
    CHECK(c.peek(1) == nullptr);
    CHECK(!c.erase(1));
    CHECK_EQ(c.size(), 0);
}

TEST("capacity one") {
    LruCache<int, int> c(1);
    CHECK(!c.put(1, 10).has_value());
    CHECK(!c.put(1, 11).has_value());
    const auto evicted = c.put(2, 20);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, 1);
    CHECK(c.peek(1) == nullptr);
    CHECK_EQ(must_peek(c, 2), 20);
    CHECK(c.erase(2));
    CHECK_EQ(c.size(), 0);
    CHECK(!c.put(3, 30).has_value());
    CHECK_EQ(c.size(), 1);
}

TEST("erase frees a place, and keeps the order of the rest") {
    LruCache<int, int> c(3);
    for (int i = 1; i <= 3; ++i) c.put(i, i);
    CHECK(c.erase(2));
    CHECK(!c.erase(2));
    CHECK_EQ(c.size(), 2);
    CHECK_MSG(!c.put(4, 4).has_value(), "put evicted a key although erase had made room");
    auto evicted = c.put(5, 5);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, 1);
    evicted = c.put(6, 6);
    CHECK(evicted.has_value());
    CHECK_EQ(*evicted, 3);
}

TEST("pointers stay valid while their entry is cached") {
    LruCache<int, std::string> c(64);
    const std::string text(100, 'x');
    c.put(0, text);
    const std::string* p = c.get(0);
    CHECK(p != nullptr);
    for (int i = 1; i < 64; ++i) c.put(i, "other");
    for (int i = 63; i > 0; --i) c.get(i);
    c.erase(5);
    CHECK_EQ(*p, text);
    c.put(0, "new");
    CHECK_EQ(*p, "new");
    CHECK(c.get(0) == p);
}

TEST("move-only values") {
    LruCache<int, std::unique_ptr<int>> c(2);
    c.put(1, std::make_unique<int>(10));
    c.put(2, std::make_unique<int>(20));
    c.put(1, std::make_unique<int>(11));
    c.put(3, std::make_unique<int>(30));
    CHECK(c.peek(2) == nullptr);
    CHECK_EQ(*must_peek(c, 1), 11);
    CHECK_EQ(*must_peek(c, 3), 30);
}

TEST("evicted, erased and overwritten values are destroyed at once") {
    LruCache<int, std::shared_ptr<int>> c(2);
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2), d = std::make_shared<int>(3);
    c.put(1, a);
    c.put(2, b);
    CHECK_EQ(a.use_count(), 2);
    c.put(3, d);
    CHECK_EQ(a.use_count(), 1);
    c.put(2, d);
    CHECK_EQ(b.use_count(), 1);
    CHECK_EQ(d.use_count(), 3);
    c.erase(2);
    c.erase(3);
    CHECK_EQ(d.use_count(), 1);
}

TEST("get, peek and overwriting don't allocate") {
    LruCache<int, int> c(100);
    for (int i = 0; i < 100; ++i) c.put(i, i);
    const auto before = jh::alloc_count();
    for (int i = 0; i < 1000; ++i) {
        c.get(i % 150);
        c.peek(i % 130);
        c.put(i % 100, i);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("the cache can't be copied") {
    CHECK_MSG((!std::is_copy_constructible_v<LruCache<int, int>>), "LruCache is copy-constructible");
    CHECK_MSG((!std::is_copy_assignable_v<LruCache<int, int>>), "LruCache is copy-assignable");
}

TEST("random operations match a simple model") {
    std::mt19937 rng(11);
    for (std::size_t cap : {1, 2, 7, 30}) {
        LruCache<int, int> c(cap);
        std::list<std::pair<int, int>> model;  // most recent first
        for (int step = 0; step < 20'000; ++step) {
            const int key = static_cast<int>(rng() % (cap * 2 + 1));
            auto it = std::find_if(model.begin(), model.end(), [&](const auto& e) { return e.first == key; });
            const bool found = it != model.end();
            const auto op = rng() % 10;
            if (op < 4) {
                std::optional<int> expected;
                if (found) model.erase(it);
                else if (model.size() == cap) {
                    expected = model.back().first;
                    model.pop_back();
                }
                model.emplace_front(key, step);
                const auto evicted = c.put(key, step);
                CHECK_EQ(evicted.has_value(), expected.has_value());
                if (expected) CHECK_EQ(*evicted, *expected);
            } else if (op < 7) {
                const int* p = c.get(key);
                CHECK_EQ(p != nullptr, found);
                if (found) {
                    CHECK_EQ(*p, it->second);
                    model.splice(model.begin(), model, it);
                }
            } else if (op < 9) {
                const int* p = c.peek(key);
                CHECK_EQ(p != nullptr, found);
                if (found) CHECK_EQ(*p, it->second);
            } else {
                CHECK_EQ(c.erase(key), found);
                if (found) model.erase(it);
            }
            CHECK_EQ(c.size(), model.size());
        }
    }
}

TEST("operations stay fast with 50,000 entries") {
    constexpr int n = 50'000;
    LruCache<int, int> c(n);
    for (int i = 0; i < n; ++i) c.put(i, i);
    for (int i = 0; i < 4 * n; ++i) CHECK(c.get(static_cast<int>(i * 7919LL % n)) != nullptr);
    for (int i = n; i < 3 * n; ++i) CHECK(c.put(i, i).has_value());
    for (int i = 2 * n; i < 3 * n; ++i) CHECK(c.erase(i));
    CHECK_EQ(c.size(), 0);
}
