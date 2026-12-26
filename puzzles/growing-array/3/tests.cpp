#include "solution.hpp"
#include "harness.hpp"
#include <cmath>
#include <malloc.h>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {
// Can be moved but not copied, has no default constructor, and knows where it was built.
struct Item {
    static inline long moves = 0, alive = 0;

    explicit Item(std::uint64_t v) : value(v), self(this) { ++alive; }
    Item(Item&& other) noexcept : value(other.checked()), self(this) { ++alive, ++moves; }
    Item& operator=(Item&& other) noexcept {
        checked();
        value = other.checked();
        ++moves;
        return *this;
    }
    ~Item() {
        checked();
        self = nullptr;
        --alive;
    }
    std::uint64_t checked() const {
        CHECK_MSG(self == this, "used an element that was never built, or was already destroyed");
        return value;
    }

    std::uint64_t value;
    const Item* self;
};
static_assert(sizeof(Item) == 16);

std::uint64_t value_of(std::size_t i) { return i * 2654435761u + 7; }
}

// Counts the bytes that come from operator new and haven't been given back. Every form is replaced.
namespace {
std::size_t held = 0, most_held = 0;

void* take(std::size_t bytes, std::size_t align) {
    void* p = align <= 16 ? std::malloc(bytes ? bytes : 1) : std::aligned_alloc(align, (bytes + align - 1) / align * align);
    if (!p) throw std::bad_alloc{};
    held += ::malloc_usable_size(p);  // exactly what was asked for, under AddressSanitizer
    most_held = std::max(most_held, held);
    return p;
}
void give(void* p) {
    if (p) held -= ::malloc_usable_size(p);
    std::free(p);
}
}
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
void* operator new(std::size_t n) { return take(n, 16); }
void* operator new[](std::size_t n) { return take(n, 16); }
void* operator new(std::size_t n, std::align_val_t a) { return take(n, static_cast<std::size_t>(a)); }
void* operator new[](std::size_t n, std::align_val_t a) { return take(n, static_cast<std::size_t>(a)); }
void* operator new(std::size_t n, const std::nothrow_t&) noexcept { try { return take(n, 16); } catch (...) { return nullptr; } }
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept { try { return take(n, 16); } catch (...) { return nullptr; } }
void* operator new(std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept { try { return take(n, static_cast<std::size_t>(a)); } catch (...) { return nullptr; } }
void* operator new[](std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept { try { return take(n, static_cast<std::size_t>(a)); } catch (...) { return nullptr; } }
void operator delete(void* p) noexcept { give(p); }
void operator delete[](void* p) noexcept { give(p); }
void operator delete(void* p, std::size_t) noexcept { give(p); }
void operator delete[](void* p, std::size_t) noexcept { give(p); }
void operator delete(void* p, std::align_val_t) noexcept { give(p); }
void operator delete[](void* p, std::align_val_t) noexcept { give(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { give(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { give(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { give(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { give(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { give(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { give(p); }

namespace {
// Adds elements up to n, and checks after each one what the most held at any moment was.
template <class A> void check_memory(A& a, std::size_t base, std::size_t n) {
    for (std::size_t i = a.size(); i < n; ++i) {
        most_held = held;
        a.push_back(Item(value_of(i)));
        const double allowed = 16.0 * (static_cast<double>(i + 1) + 10 * std::sqrt(static_cast<double>(i + 1)) + 32);
        const std::size_t used = most_held - base;
        if (static_cast<double>(used) > allowed)
            jh::fail(__LINE__, "with " + std::to_string(i + 1) + " elements, " + std::to_string(used) + " bytes were allocated, and at most " + std::to_string(static_cast<std::size_t>(allowed)) + " are allowed");
    }
}
}

SAMPLE("the example") {
    Array<std::string> names;
    CHECK_EQ(names.size(), 0);
    names.push_back("bid");
    names.push_back("ask");
    CHECK_EQ(names[1], "ask");
    CHECK_EQ(names[0], "bid");
    CHECK_EQ(names.size(), 2);
}

SAMPLE("the 1,025th push is no worse than the others") {
    Array<Item> a;
    for (std::size_t i = 0; i < 1100; ++i) {
        const long before = Item::moves;
        a.push_back(Item(value_of(i)));
        const long moved = Item::moves - before;
        CHECK_MSG(moved <= 8, "with " + std::to_string(i) + " elements in the array, one push_back moved " + std::to_string(moved));
    }
}

SAMPLE("little empty room, up to 5,000 elements") {
    const std::size_t base = held;
    Array<Item> a;
    check_memory(a, base, 5000);
}

SAMPLE("a thousand elements, and changing one") {
    Array<int> a;
    for (int i = 0; i < 1000; ++i) {
        a.push_back(i * 3);
        CHECK_EQ(a.size(), i + 1);
    }
    a[500] = -1;
    for (int i = 0; i < 1000; ++i) CHECK_EQ(a[static_cast<std::size_t>(i)], i == 500 ? -1 : i * 3);
}

TEST("elements that can't be copied") {
    Array<std::unique_ptr<std::string>> a;
    for (int i = 0; i < 300; ++i) a.push_back(std::make_unique<std::string>("a string that's too long to be stored inside the object " + std::to_string(i)));
    for (int i = 0; i < 300; ++i) CHECK_EQ(*a[static_cast<std::size_t>(i)], "a string that's too long to be stored inside the object " + std::to_string(i));
}

TEST("adding an element of the array to itself") {
    Array<std::string> a;
    a.push_back("a string that's too long to be stored inside the object");
    for (int i = 0; i < 200; ++i) a.push_back(a[0]);
    for (std::size_t i = 0; i < 201; ++i) CHECK_EQ(a[i], "a string that's too long to be stored inside the object");
}

TEST("every element is right at every size") {
    Array<Item> a;
    for (std::size_t n = 0; n < 1500; ++n) {
        a.push_back(Item(value_of(n)));
        for (std::size_t i = 0; i <= n; ++i) CHECK_EQ(a[i].checked(), value_of(i));
    }
}

TEST("every element is destroyed once") {
    for (const std::size_t n : {0, 1, 2, 3, 4, 5, 7, 8, 9, 100, 1000, 1023, 1024, 1025}) {
        {
            Array<Item> a;
            for (std::size_t i = 0; i < n; ++i) a.push_back(Item(i));
            CHECK_MSG(Item::alive >= static_cast<long>(n), "some elements were destroyed too early");
        }
        CHECK_MSG(Item::alive == 0, std::to_string(Item::alive) + " objects were left after an array of " + std::to_string(n) + " was destroyed");
    }
}

TEST("few moves on average") {
    Array<Item> a;
    constexpr long n = 100'000;
    Item::moves = 0;
    for (long i = 0; i < n; ++i) {
        a.push_back(Item(value_of(static_cast<std::size_t>(i))));
        CHECK_MSG(Item::moves <= 10 * n, "already more than 10 moves for each of " + std::to_string(n) + " pushes, after only " + std::to_string(i + 1));
    }
    for (std::size_t i = 0; i < static_cast<std::size_t>(n); i += 97) CHECK_EQ(a[i].checked(), value_of(i));
}

TEST("no single push moves more than 8") {
    Array<Item> a;
    for (std::size_t i = 0; i < 300'000; ++i) {
        const long before = Item::moves;
        a.push_back(Item(value_of(i)));
        const long moved = Item::moves - before;
        CHECK_MSG(moved <= 8, "with " + std::to_string(i) + " elements in the array, one push_back moved " + std::to_string(moved));
    }
    for (std::size_t i = 0; i < 300'000; ++i) CHECK_EQ(a[i].checked(), value_of(i));
}

TEST("little empty room, up to two million elements") {
    CHECK_MSG(sizeof(Array<Item>) < 1024, "the object is " + std::to_string(sizeof(Array<Item>)) + " bytes");
    const std::size_t base = held;
    {
        std::vector<char> known(1000);
        CHECK_EQ(held - base, 1000);  // the count is exact
    }
    {
        Array<Item> a;
        check_memory(a, base, 2'000'000);
        for (std::size_t i = 0; i < a.size(); ++i) CHECK_MSG(a[i].checked() == value_of(i), "element " + std::to_string(i) + " is wrong");
    }
    CHECK_MSG(held == base, "some memory wasn't given back");
}

PERF_TEST("indexing doesn't slow down as the array grows") {
    constexpr std::size_t n = 4'000'000, reads = 20'000;
    Array<std::uint64_t> a;
    for (std::size_t i = 0; i < n; ++i) a.push_back(value_of(i));
    std::mt19937 rng(3);
    std::vector<std::size_t> where(reads);
    for (std::size_t& w : where) w = rng() % n;

    // The baseline: finds the block by adding up sizes, 1 + 2 + 3 + ... until it gets there.
    std::vector<std::size_t> sizes;
    for (std::size_t total = 0; total < n; total += sizes.back()) sizes.push_back(sizes.size() + 1);
    const double walk = jh::best_ns(5, [&] {
        for (const std::size_t w : where) {
            std::size_t k = 0;
            for (std::size_t end = sizes[0]; end <= w; end += sizes[k]) {
                ++k;
                jh::do_not_optimize(k);
            }
            jh::do_not_optimize(k);
        }
    });
    for (const std::size_t w : where) CHECK_EQ(a[w], value_of(w));
    const double index = jh::best_ns(5, [&] {
        for (const std::size_t w : where) jh::do_not_optimize(a[w]);
    });
    jh::metric("one read", index / reads, "ns");
    jh::metric("adding up the block sizes", walk / reads, "ns");
    CHECK_MSG(index * 3 < walk, "a read took " + std::to_string(index / reads) + " ns, and adding up the block sizes " + std::to_string(walk / reads) + " ns");
}
