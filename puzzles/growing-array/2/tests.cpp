#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <string>
#include <utility>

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
