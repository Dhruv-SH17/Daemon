#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <list>

SAMPLE("the last block can be given back") {
    alignas(16) std::byte memory[1024];
    BufferResource r(memory);
    void* a = r.allocate(100, 1);
    CHECK(a == memory);
    void* b = r.allocate(50, 1);
    CHECK_EQ(r.used(), 150);
    r.deallocate(a, 100, 1);
    CHECK_EQ(r.used(), 150);
    r.deallocate(b, 50, 1);
    CHECK_EQ(r.used(), 100);
    CHECK(r.allocate(10, 1) == b);
}

SAMPLE("a vector never touches the heap") {
    alignas(16) std::byte memory[4096];
    BufferResource r(memory);
    const auto before = jh::alloc_count();
    std::pmr::vector<int> v(&r);
    for (int i = 0; i < 100; ++i) v.push_back(i);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(v[99], 99);
    CHECK(reinterpret_cast<std::byte*>(v.data()) >= memory);
    CHECK(reinterpret_cast<std::byte*>(v.data()) < memory + sizeof memory);
}

TEST("addresses are aligned, whatever the buffer's own alignment") {
    alignas(64) std::byte memory[512];
    BufferResource r(std::span<std::byte>(memory + 1, 500));
    for (std::size_t align : {1, 8, 2, 64, 16, 4}) {
        void* p = r.allocate(3, align);
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(p) % align, 0);
    }
}

TEST("throws when full, and changes nothing") {
    alignas(16) std::byte memory[64];
    BufferResource r(memory);
    void* a = r.allocate(60, 1);
    CHECK_THROWS_AS(r.allocate(5, 1), std::bad_alloc);
    CHECK_THROWS_AS(r.allocate(1, 8), std::bad_alloc);
    volatile std::size_t huge = SIZE_MAX;  // volatile, so that the compiler doesn't warn
    CHECK_THROWS_AS(r.allocate(huge, 1), std::bad_alloc);
    CHECK_EQ(r.used(), 60);
    CHECK(r.allocate(4, 1) == memory + 60);
    CHECK_THROWS_AS(r.allocate(1, 1), std::bad_alloc);
    (void)a;
}

TEST("a steady push and pop pattern doesn't run out") {
    alignas(16) std::byte memory[256];
    BufferResource r(memory);
    std::pmr::list<int> l(&r);
    for (int i = 0; i < 10'000; ++i) {
        l.push_back(i);
        l.pop_back();
    }
    CHECK(l.empty());
}

TEST("only equal to itself") {
    std::byte m1[8], m2[8];
    BufferResource a(m1), b(m2);
    CHECK(a.is_equal(a));
    CHECK(!a.is_equal(b));
}
