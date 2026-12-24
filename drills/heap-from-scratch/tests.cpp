#include "solution.hpp"
#include "harness.hpp"
#include <cmath>
#include <memory>
#include <queue>
#include <random>

SAMPLE("the example") {
    MinHeap<int> h({5, 1, 4});
    h.push(2);
    CHECK_EQ(h.size(), 4);
    CHECK_EQ(h.pop(), 1);
    CHECK_EQ(h.pop(), 2);
    CHECK_EQ(h.top(), 4);
}

SAMPLE("push and pop in order") {
    MinHeap<int> h;
    CHECK(h.empty());
    for (int x : {3, 9, 3, 1, 7, 0}) h.push(x);
    std::vector<int> out;
    while (!h.empty()) out.push_back(h.pop());
    CHECK_EQ(out, (std::vector<int>{0, 1, 3, 3, 7, 9}));
}

TEST("a custom order and move-only items") {
    struct ByValue {
        bool operator()(const std::unique_ptr<int>& a, const std::unique_ptr<int>& b) const { return *a > *b; }
    };
    MinHeap<std::unique_ptr<int>, ByValue> h;
    for (int x : {4, 8, 1, 6}) h.push(std::make_unique<int>(x));
    for (int want : {8, 6, 4, 1}) CHECK_EQ(*h.pop(), want);
    CHECK(h.empty());
}

TEST("every small size builds a valid heap") {
    std::mt19937 rng(1);
    for (std::size_t n = 0; n <= 40; ++n) {
        std::vector<int> v(n);
        for (int& x : v) x = static_cast<int>(rng() % 20);
        MinHeap<int> h(v);
        std::sort(v.begin(), v.end());
        for (int want : v) CHECK_EQ(h.pop(), want);
        CHECK(h.empty());
    }
}

TEST("matches std::priority_queue on random operations") {
    MinHeap<int> h;
    std::priority_queue<int, std::vector<int>, std::greater<int>> ref;
    std::mt19937 rng(2);
    for (int i = 0; i < 50'000; ++i) {
        if (ref.empty() || rng() % 5 < 3) {
            const int x = static_cast<int>(rng() % 1000);
            h.push(x);
            ref.push(x);
        } else {
            CHECK_EQ(h.pop(), ref.top());
            ref.pop();
        }
        if (!ref.empty()) CHECK_EQ(h.top(), ref.top());
    }
}

static std::size_t g_compares = 0;
struct Counting {
    bool operator()(int a, int b) const { ++g_compares; return a < b; }
};

TEST("the build is linear and each operation is logarithmic") {
    constexpr int n = 1 << 16;
    std::vector<int> v(n);
    for (int i = 0; i < n; ++i) v[static_cast<std::size_t>(i)] = n - i;  // worst case for pushing
    g_compares = 0;
    MinHeap<int, Counting> h(v);
    CHECK_MSG(g_compares <= 3u * n, "building made " + std::to_string(g_compares) + " comparisons, more than 3 * n");
    for (int i = 0; i < 1000; ++i) {
        const double limit = 2 * std::log2(static_cast<double>(h.size())) + 2;
        g_compares = 0;
        h.pop();
        CHECK_MSG(static_cast<double>(g_compares) <= limit, "pop made too many comparisons");
        g_compares = 0;
        h.push(-i);
        CHECK_MSG(static_cast<double>(g_compares) <= limit, "push made too many comparisons");
    }
}
