#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("a page that was used again survives") {
    ClockCache c(3);
    CHECK_EQ(c.access(1), -2);
    CHECK_EQ(c.access(2), -2);
    CHECK_EQ(c.access(3), -2);
    CHECK_EQ(c.access(4), 1);
    CHECK_EQ(c.access(2), -1);
    CHECK_EQ(c.access(5), 3);
}

TEST("one frame") {
    ClockCache c(1);
    CHECK_EQ(c.access(0), -2);
    CHECK_EQ(c.access(0), -1);
    CHECK_EQ(c.access(7), 0);
    CHECK_EQ(c.access(0), 7);
}

TEST("a scan that is one page too big always misses") {
    ClockCache c(4);
    for (int i = 0; i < 4; ++i) CHECK_EQ(c.access(i), -2);
    for (int i = 4; i < 40; ++i) CHECK_EQ(c.access(i % 5), (i + 1) % 5);
}

// Follows the description word for word, with a linear search.
struct Reference {
    std::vector<int> page, bit;
    std::size_t hand = 0;
    explicit Reference(std::size_t n) : page(n, -1), bit(n, 0) {}
    int access(int p) {
        for (std::size_t i = 0; i < page.size(); ++i)
            if (page[i] == p) return bit[i] = 1, -1;
        for (std::size_t i = 0; i < page.size(); ++i)
            if (page[i] == -1) return page[i] = p, bit[i] = 1, -2;
        while (bit[hand]) bit[hand] = 0, hand = (hand + 1) % page.size();
        const int out = page[hand];
        page[hand] = p, bit[hand] = 1, hand = (hand + 1) % page.size();
        return out;
    }
};

TEST("random accesses against a simple reference") {
    std::mt19937 rng(11);
    for (int frames : {1, 2, 3, 7, 16}) {
        ClockCache c(frames);
        Reference r(static_cast<std::size_t>(frames));
        for (int i = 0; i < 5000; ++i) {
            // Low pages are popular, so that hits matter.
            const int p = static_cast<int>(std::min(rng() % 40, rng() % 40));
            CHECK_EQ(c.access(p), r.access(p));
        }
    }
}
