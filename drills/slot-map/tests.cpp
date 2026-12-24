#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <unordered_map>

SAMPLE("handles survive other values being erased") {
    SlotMap<int> m;
    const Handle a = m.insert(10);
    const Handle b = m.insert(20);
    CHECK(m.get(a) != nullptr);
    CHECK_EQ(*m.get(a), 10);
    CHECK(m.erase(a));
    CHECK(m.get(a) == nullptr);
    CHECK(m.get(b) != nullptr);
    CHECK_EQ(*m.get(b), 20);
    CHECK_EQ(m.size(), 1);
}

SAMPLE("a stale handle stays stale when its slot is used again") {
    SlotMap<int> m;
    const Handle a = m.insert(1);
    CHECK(m.erase(a));
    CHECK(!m.erase(a));
    const Handle c = m.insert(2);
    CHECK(m.get(a) == nullptr);
    CHECK(!m.erase(a));
    CHECK_EQ(*m.get(c), 2);
}

TEST("a default handle is never valid") {
    SlotMap<int> m;
    CHECK(m.get(Handle{}) == nullptr);
    m.insert(5);
    CHECK(m.get(Handle{}) == nullptr);
    CHECK(!m.erase(Handle{}));
}

TEST("erasing the last value, and holding move-only values") {
    SlotMap<std::unique_ptr<int>> m;
    const Handle a = m.insert(std::make_unique<int>(1));
    const Handle b = m.insert(std::make_unique<int>(2));
    CHECK(m.erase(b));
    CHECK_EQ(**m.get(a), 1);
    CHECK(m.erase(a));
    CHECK_EQ(m.size(), 0);
    CHECK(m.values().empty());
}

TEST("slots are used again") {
    SlotMap<int> m;
    for (int i = 0; i < 10; ++i) CHECK(m.erase(m.insert(i)));
    const auto before = jh::alloc_count();
    for (int i = 0; i < 100'000; ++i) {
        const Handle h = m.insert(i);
        CHECK(m.erase(h));
    }
    CHECK_MSG(jh::alloc_count() - before <= 4, "the map keeps growing although it is almost empty");
}

TEST("matches a reference on random operations") {
    SlotMap<int> m;
    struct Entry { Handle h; int value; };
    std::vector<Entry> live;
    std::vector<Handle> dead;
    std::mt19937 rng(8);
    for (int i = 0; i < 20'000; ++i) {
        if (live.empty() || rng() % 100 < 51) {
            live.push_back({m.insert(i), i});
        } else {
            const std::size_t k = rng() % live.size();
            CHECK(m.erase(live[k].h));
            dead.push_back(live[k].h);
            live[k] = live.back();
            live.pop_back();
        }
        if (!live.empty()) {
            const Entry& e = live[rng() % live.size()];
            CHECK(m.get(e.h) != nullptr);
            CHECK_EQ(*m.get(e.h), e.value);
        }
        if (!dead.empty()) CHECK(m.get(dead[rng() % dead.size()]) == nullptr);
        CHECK_EQ(m.size(), live.size());
    }
    long long sum = 0, want = 0;
    for (int v : m.values()) sum += v;
    for (const auto& e : live) want += e.value;
    CHECK_EQ(sum, want);
}
