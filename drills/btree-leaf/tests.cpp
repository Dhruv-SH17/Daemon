#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>

template <std::size_t N> static std::vector<std::int64_t> used(const Leaf<N>& l) {
    return {l.keys.begin(), l.keys.begin() + static_cast<std::ptrdiff_t>(l.count)};
}
using Keys = std::vector<std::int64_t>;

SAMPLE("insert in order, then split") {
    Leaf<4> leaf, right;
    for (int k : {40, 10, 30, 20}) CHECK_EQ(insert(leaf, k, right), Inserted::yes);
    CHECK_EQ(used(leaf), (Keys{10, 20, 30, 40}));
    CHECK_EQ(count_less(leaf, 30), 2);
    CHECK_EQ(insert(leaf, 25, right), Inserted::split);
    CHECK_EQ(used(leaf), (Keys{10, 20, 25}));
    CHECK_EQ(used(right), (Keys{30, 40}));
}

SAMPLE("a duplicate changes nothing, even in a full leaf") {
    Leaf<4> leaf, right;
    for (int k : {1, 2, 3, 4}) insert(leaf, k, right);
    CHECK_EQ(insert(leaf, 3, right), Inserted::already_there);
    CHECK_EQ(used(leaf), (Keys{1, 2, 3, 4}));
    CHECK_EQ(right.count, 0);
}

TEST("count_less at the edges") {
    Leaf<6> leaf, right;
    CHECK_EQ(count_less(leaf, 5), 0);
    for (int k : {10, 20, 30}) insert(leaf, k, right);
    CHECK_EQ(count_less(leaf, 5), 0);
    CHECK_EQ(count_less(leaf, 10), 0);
    CHECK_EQ(count_less(leaf, 11), 1);
    CHECK_EQ(count_less(leaf, 30), 2);
    CHECK_EQ(count_less(leaf, INT64_MAX), 3);
}

TEST("a split puts the new key on the correct side") {
    for (std::int64_t k : {5, 15, 25, 35, 45}) {
        Leaf<4> leaf, right;
        for (int x : {10, 20, 30, 40}) insert(leaf, x, right);
        CHECK_EQ(insert(leaf, k, right), Inserted::split);
        Keys left{10, 20}, r{30, 40};
        Keys& side = k > 30 ? r : left;
        side.push_back(k);
        std::sort(side.begin(), side.end());
        CHECK_EQ(used(leaf), left);
        CHECK_EQ(used(right), r);
    }
}

TEST("unused entries are never read as keys") {
    Leaf<4> leaf, right;
    leaf.keys = {7, 7, 7, 7};
    CHECK_EQ(insert(leaf, 7, right), Inserted::yes);
    CHECK_EQ(used(leaf), (Keys{7}));
    CHECK_EQ(insert(leaf, 9, right), Inserted::yes);
    CHECK_EQ(used(leaf), (Keys{7, 9}));
}

TEST("random inserts match a set") {
    std::mt19937_64 rng(4);
    for (int round = 0; round < 2000; ++round) {
        Leaf<16> leaf, right;
        std::set<std::int64_t> ref;
        for (;;) {
            const auto k = static_cast<std::int64_t>(rng() % 60) - 30;
            const bool fresh = ref.insert(k).second;
            const Inserted r = insert(leaf, k, right);
            CHECK_EQ(r == Inserted::already_there, !fresh);
            Keys all = used(leaf);
            const Keys more = used(right);
            all.insert(all.end(), more.begin(), more.end());
            CHECK_EQ(all, Keys(ref.begin(), ref.end()));
            if (r == Inserted::split) break;
        }
        CHECK_EQ(leaf.count + right.count, 17);
        CHECK(leaf.count == 8 || right.count == 8);
    }
}
