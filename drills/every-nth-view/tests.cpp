#include "solution.hpp"
#include "harness.hpp"
#include <forward_list>

static auto collect(auto&& range) {
    std::vector<int> out;
    for (int x : range) out.push_back(x);
    return out;
}
using V = std::vector<int>;

SAMPLE("the example") {
    V v{10, 11, 12, 13, 14};
    CHECK_EQ(collect(EveryNth(v, 2)), (V{10, 12, 14}));
    CHECK_EQ(collect(EveryNth(v, 3)), (V{10, 13}));
}

SAMPLE("a step of 1, and one longer than the range") {
    V v{1, 2, 3};
    CHECK_EQ(collect(EveryNth(v, 1)), v);
    CHECK_EQ(collect(EveryNth(v, 100)), (V{1}));
}

TEST("every length and step") {
    for (int size = 0; size <= 12; ++size)
        for (int n = 1; n <= 14; ++n) {
            V v, expected;
            for (int i = 0; i < size; ++i) {
                v.push_back(i);
                if (i % n == 0) expected.push_back(i);
            }
            v.shrink_to_fit();
            CHECK_EQ(collect(EveryNth(v, n)), expected);
        }
}

TEST("a forward list, and an empty one") {
    std::forward_list<int> l{1, 2, 3, 4, 5, 6}, none;
    CHECK_EQ(collect(EveryNth(l, 4)), (V{1, 5}));
    CHECK_EQ(collect(EveryNth(none, 4)), V{});
}

TEST("models view and forward_range") {
    using E = decltype(EveryNth(std::declval<V&>(), 2));
    CHECK(std::ranges::view<E>);
    CHECK(std::ranges::forward_range<E>);
    CHECK(std::is_same_v<std::ranges::range_reference_t<E>, int&>);
}

TEST("items can be changed through the view") {
    V v{1, 2, 3, 4, 5};
    for (int& x : EveryNth(v, 2)) x = 0;
    CHECK_EQ(v, (V{0, 2, 0, 4, 0}));
}

TEST("works in a pipeline, on either side") {
    V v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    auto even = [](int x) { return x % 2 == 0; };
    CHECK_EQ(collect(EveryNth(v | std::views::filter(even), 2)), (V{2, 6, 10}));
    CHECK_EQ(collect(EveryNth(v, 3) | std::views::filter(even) | std::views::take(1)), (V{4}));
}

TEST("can be read twice") {
    V v{1, 2, 3, 4};
    auto e = EveryNth(v, 3);
    CHECK_EQ(collect(e), (V{1, 4}));
    CHECK_EQ(collect(e), (V{1, 4}));
}
