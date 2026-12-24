#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstdint>
#include <cstring>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

template <class T> using AVec = std::vector<T, ArenaAllocator<T>>;
template <class T> using AList = std::list<T, ArenaAllocator<T>>;

static std::uintptr_t addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

SAMPLE("allocations are aligned and tightly packed") {
    Arena arena(1024);
    CHECK_EQ(arena.capacity(), 1024);
    CHECK_EQ(arena.used(), 0);
    char* a = static_cast<char*>(arena.allocate(1, 1));
    char* b = static_cast<char*>(arena.allocate(8, 8));
    CHECK_EQ(arena.used(), 16);
    CHECK_EQ(addr(b) % 8, 0);
    CHECK_EQ(b - a, 8);
}

SAMPLE("a vector keeps its elements in the arena") {
    Arena arena(1024);
    AVec<int> v{ArenaAllocator<int>(arena)};
    v.push_back(42);
    CHECK_EQ(v[0], 42);
    CHECK(arena.used() >= sizeof(int));
    CHECK(arena.used() <= 1024);
}

SAMPLE("a request that doesn't fit throws and changes nothing") {
    Arena arena(64);
    arena.allocate(40, 8);
    CHECK_THROWS_AS(arena.allocate(25, 1), std::bad_alloc);
    CHECK_EQ(arena.used(), 40);
    arena.allocate(24, 8);
    CHECK_EQ(arena.used(), 64);
}

TEST("the address is aligned, not just the offset") {
    for (std::size_t size : {600u, 1000u, 5000u, 9000u, 20000u, 70000u})
        for (std::size_t align = 1; align <= 256; align *= 2) {
            Arena arena(size);
            CHECK_EQ(addr(arena.allocate(1, 1)) % 16, 0);
            for (int i = 0; i < 2; ++i) {
                void* p = arena.allocate(3, align);
                CHECK_EQ(addr(p) % align, 0);
                std::memset(p, 0xff, 3);
            }
            CHECK(arena.used() <= 1 + 2 * (3 + align - 1));
        }
}

TEST("padding counts towards what fits") {
    Arena arena(32);
    arena.allocate(17, 1);
    CHECK_THROWS_AS(arena.allocate(9, 8), std::bad_alloc);
    CHECK_THROWS_AS(arena.allocate(1, 16), std::bad_alloc);
    CHECK_EQ(arena.used(), 17);
    void* p = arena.allocate(8, 8);
    std::memset(p, 1, 8);
    CHECK_EQ(arena.used(), 32);
}

TEST("huge requests throw instead of wrapping around") {
    Arena arena(256);
    arena.allocate(10, 1);
    for (std::size_t back = 0; back < 300; back += 7) {
        CHECK_THROWS_AS(arena.allocate(SIZE_MAX - back, 1), std::bad_alloc);
        CHECK_THROWS_AS(arena.allocate(SIZE_MAX - back, 64), std::bad_alloc);
    }
    CHECK_EQ(arena.used(), 10);
    ArenaAllocator<double> alloc(arena);
    const std::size_t wraps_to_8 = SIZE_MAX / 8 + 2;  // times 8 is 8, modulo 2^64
    CHECK_THROWS_AS(alloc.allocate(wraps_to_8), std::bad_alloc);
    CHECK_EQ(arena.used(), 10);
}

TEST("exact fit, zero bytes and reset") {
    Arena arena(100);
    void* first = arena.allocate(100, 16);
    std::memset(first, 7, 100);
    CHECK_THROWS_AS(arena.allocate(1, 1), std::bad_alloc);
    CHECK(arena.allocate(0, 1) != nullptr);
    CHECK_EQ(arena.used(), 100);
    arena.reset();
    CHECK_EQ(arena.used(), 0);
    CHECK_EQ(arena.capacity(), 100);
    CHECK_MSG(arena.allocate(100, 1) == first, "after a reset the block isn't reused from its start");
}

TEST("one allocation for the block, and none afterwards") {
    const auto start = jh::alloc_count();
    Arena arena(1 << 20);
    CHECK(jh::alloc_count() - start <= 1);
    const auto before = jh::alloc_count();
    {
        AVec<int> v{ArenaAllocator<int>(arena)};
        for (int i = 0; i < 1000; ++i) v.push_back(i);
        AList<int> l{ArenaAllocator<int>(arena)};
        for (int i = 0; i < 100; ++i) l.push_front(i);
        CHECK_EQ(std::accumulate(v.begin(), v.end(), 0), 499'500);
        CHECK_EQ(std::accumulate(l.begin(), l.end(), 0), 4950);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("node-based containers, strings and allocate_shared") {
    Arena arena(1 << 20);
    const auto before = jh::alloc_count();
    {
        using Pair = std::pair<const int, double>;
        ArenaAllocator<Pair> alloc(arena);
        std::map<int, double, std::less<int>, ArenaAllocator<Pair>> m(alloc);
        std::unordered_map<int, double, std::hash<int>, std::equal_to<int>, ArenaAllocator<Pair>> h(alloc);
        for (int i = 0; i < 1000; ++i) {
            m[i * 7 % 1000] = i;
            h[i * 7 % 1000] = i;
        }
        for (int i = 0; i < 1000; i += 2) {
            m.erase(i);
            h.erase(i);
        }
        CHECK_EQ(m.size(), 500);
        CHECK_EQ(h.size(), 500);
        for (const auto& [k, x] : m) CHECK_EQ(h.at(k), x);

        using AString = std::basic_string<char, std::char_traits<char>, ArenaAllocator<char>>;
        AString s(ArenaAllocator<char>{arena});
        for (int i = 0; i < 200; ++i) s += 'x';
        CHECK_EQ(s.size(), 200);

        auto p = std::allocate_shared<long>(ArenaAllocator<long>(arena), 77L);
        CHECK_EQ(*p, 77);
        CHECK_EQ(addr(p.get()) % alignof(long), 0);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("equality compares arenas, across value types") {
    Arena a(64), b(64);
    ArenaAllocator<int> x(a), y(a), z(b);
    ArenaAllocator<double> d(x), e(z);
    CHECK(x == y);
    CHECK(x != z);
    CHECK(x == d);
    CHECK(z == e);
    CHECK(d != z);
    CHECK_MSG(d.arena() == &a, "the converting constructor didn't keep the arena");
    CHECK_MSG(!std::allocator_traits<ArenaAllocator<int>>::is_always_equal::value,
              "is_always_equal is true, but allocators on different arenas differ");
}

TEST("deallocate does nothing") {
    Arena arena(256);
    ArenaAllocator<int> alloc(arena);
    int* p = alloc.allocate(4);
    const auto used = arena.used();
    CHECK_EQ(used, 16);
    alloc.deallocate(p, 4);
    CHECK_EQ(arena.used(), used);
}

struct alignas(64) Line { int x; };

TEST("over-aligned element types") {
    Arena arena(4096);
    arena.allocate(3, 1);
    AVec<Line> v{ArenaAllocator<Line>(arena)};
    v.reserve(4);
    for (int i = 0; i < 4; ++i) v.push_back(Line{i});
    CHECK_EQ(addr(v.data()) % 64, 0);
    AList<Line> l{ArenaAllocator<Line>(arena)};
    l.push_back(Line{9});
    CHECK_EQ(addr(&l.front()) % 64, 0);
}

TEST("move assignment takes the allocator along with the buffer") {
    Arena a(4096), b(4096);
    AVec<int> x{ArenaAllocator<int>(a)}, y{ArenaAllocator<int>(b)};
    x.assign({1, 2, 3});
    y.assign({4, 5, 6, 7});
    const int* data = y.data();
    const auto used_a = a.used(), used_b = b.used();
    x = std::move(y);
    CHECK_MSG(x.data() == data, "move assignment moved the elements one by one instead of taking the buffer");
    CHECK_MSG(x.get_allocator().arena() == &b, "move assignment didn't take the allocator");
    CHECK_EQ((std::vector<int>(x.begin(), x.end())), (std::vector<int>{4, 5, 6, 7}));
    CHECK_EQ(a.used(), used_a);
    CHECK_EQ(b.used(), used_b);
}

TEST("copy assignment keeps the target's allocator") {
    Arena a(4096), b(4096);
    AVec<int> x{ArenaAllocator<int>(a)}, y{ArenaAllocator<int>(b)};
    y.assign({4, 5, 6, 7});
    const auto used_b = b.used();
    x = y;
    CHECK_MSG(x.get_allocator().arena() == &a, "copy assignment replaced the target's allocator");
    CHECK_EQ((std::vector<int>(x.begin(), x.end())), (std::vector<int>{4, 5, 6, 7}));
    CHECK_EQ(b.used(), used_b);
}

TEST("swap exchanges the allocators too") {
    CHECK_MSG(std::allocator_traits<ArenaAllocator<int>>::propagate_on_container_swap::value,
              "without propagate_on_container_swap, swapping containers from different arenas is undefined");
    Arena a(4096), b(4096);
    AList<int> x{ArenaAllocator<int>(a)}, y{ArenaAllocator<int>(b)};
    x.assign({1, 2});
    y.assign({3, 4, 5});
    x.swap(y);
    CHECK(x.get_allocator().arena() == &b);
    CHECK(y.get_allocator().arena() == &a);
    CHECK_EQ(x.size(), 3);
    CHECK_EQ(y.size(), 2);
    const auto used_a = a.used();
    x.push_back(6);
    CHECK_EQ(a.used(), used_a);
}

TEST("random allocations never overlap") {
    std::mt19937 rng(7);
    Arena arena(1 << 16);
    for (int round = 0; round < 20; ++round) {
        arena.reset();
        std::uintptr_t end = 0;
        std::size_t payload = 0;
        for (;;) {
            const std::size_t bytes = rng() % 200 + 1, align = std::size_t{1} << rng() % 8;
            void* p = nullptr;
            const auto used = arena.used();
            try {
                p = arena.allocate(bytes, align);
            } catch (const std::bad_alloc&) {
                CHECK_EQ(arena.used(), used);
                break;
            }
            CHECK_EQ(addr(p) % align, 0);
            CHECK(addr(p) >= end);
            end = addr(p) + bytes;
            payload += bytes;
            CHECK(arena.used() >= payload);
            CHECK(arena.used() <= arena.capacity());
            std::memset(p, round, bytes);
        }
        CHECK(arena.used() > (1 << 16) - 400);
    }
}
