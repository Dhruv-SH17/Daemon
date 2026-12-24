#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <unordered_map>

SAMPLE("insert, find and erase") {
    ChainedMap<int> m;
    CHECK(m.insert(7, 100));
    CHECK(!m.insert(7, 200));
    CHECK(m.find(7) != nullptr);
    CHECK_EQ(*m.find(7), 100);
    CHECK_EQ(m.size(), 1);
    CHECK(m.erase(7));
    CHECK(m.find(7) == nullptr);
    CHECK(!m.erase(7));
    CHECK_EQ(m.size(), 0);
}

SAMPLE("doubles only when size would pass the bucket count") {
    ChainedMap<int> m;
    CHECK_EQ(m.buckets(), 8);
    for (int i = 0; i < 8; ++i) CHECK(m.insert(static_cast<std::uint64_t>(i), i));
    CHECK_EQ(m.buckets(), 8);
    CHECK(!m.insert(3, 0));  // a duplicate needs no room
    CHECK_EQ(m.buckets(), 8);
    CHECK(m.insert(8, 8));
    CHECK_EQ(m.buckets(), 16);
    for (int i = 0; i < 9; ++i) {
        CHECK(m.find(static_cast<std::uint64_t>(i)) != nullptr);
        CHECK_EQ(*m.find(static_cast<std::uint64_t>(i)), i);
    }
}

TEST("pointers stay valid while the map grows") {
    ChainedMap<int> m;
    m.insert(1, 11);
    int* p = m.find(1);
    for (std::uint64_t i = 2; i < 5000; ++i) m.insert(i, 0);
    CHECK(m.find(1) == p);
    CHECK_EQ(*p, 11);
}

TEST("holds move-only values, and frees everything") {
    ChainedMap<std::unique_ptr<int>> m;
    for (std::uint64_t i = 0; i < 100; ++i) CHECK(m.insert(i, std::make_unique<int>(static_cast<int>(i))));
    for (std::uint64_t i = 0; i < 100; i += 2) CHECK(m.erase(i));
    for (std::uint64_t i = 0; i < 100; ++i) CHECK_EQ(m.find(i) != nullptr, i % 2 == 1);
}

TEST("erase works at the front, middle and end of a chain") {
    // Find five keys that share a bucket while there are 8 buckets.
    std::vector<std::uint64_t> keys;
    for (std::uint64_t k = 0; keys.size() < 5; ++k)
        if ((mix(k) & 7) == 3) keys.push_back(k);
    for (std::size_t dead = 0; dead < 5; ++dead) {
        ChainedMap<int> m;
        for (auto k : keys) m.insert(k, 1);
        CHECK(m.erase(keys[dead]));
        for (std::size_t i = 0; i < 5; ++i) CHECK_EQ(m.find(keys[i]) != nullptr, i != dead);
    }
}

TEST("matches a reference on random operations") {
    ChainedMap<std::uint64_t> m;
    std::unordered_map<std::uint64_t, std::uint64_t> ref;
    std::mt19937_64 rng(5);
    for (int i = 0; i < 50'000; ++i) {
        const std::uint64_t k = rng() % 700;
        switch (rng() % 3) {
            case 0: CHECK_EQ(m.insert(k, static_cast<std::uint64_t>(i)), ref.emplace(k, i).second); break;
            case 1: CHECK_EQ(m.erase(k), ref.erase(k) == 1); break;
            default: {
                const auto* p = m.find(k);
                const auto it = ref.find(k);
                CHECK_EQ(p != nullptr, it != ref.end());
                if (p) CHECK_EQ(*p, it->second);
            }
        }
        CHECK_EQ(m.size(), ref.size());
    }
}
