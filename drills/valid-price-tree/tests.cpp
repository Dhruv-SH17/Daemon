#include "solution.hpp"
#include "harness.hpp"
#include <deque>
#include <random>
namespace {
// Builds trees whose nodes are freed when the test ends.
struct Pool {
    std::deque<TreeNode> nodes;
    TreeNode* operator()(std::int64_t key, TreeNode* l = nullptr, TreeNode* r = nullptr) {
        return &nodes.emplace_back(TreeNode{key, l, r});
    }
};
void in_order(const TreeNode* n, std::vector<std::int64_t>& out) {
    if (!n) return;
    in_order(n->left, out), out.push_back(n->key), in_order(n->right, out);
}
}  // namespace

SAMPLE("the example is invalid") {
    Pool t;
    CHECK(!is_valid(t(5, t(3), t(8, t(4), t(9)))));
}

SAMPLE("small valid trees") {
    Pool t;
    CHECK(is_valid(nullptr));
    CHECK(is_valid(t(1)));
    CHECK(is_valid(t(5, t(3), t(8, t(6), t(9)))));
}

TEST("repeated keys are invalid") {
    Pool t;
    CHECK(!is_valid(t(5, t(5))));
    CHECK(!is_valid(t(5, nullptr, t(5))));
}

TEST("extreme keys") {
    Pool t;
    CHECK(is_valid(t(INT64_MIN)));
    CHECK(is_valid(t(INT64_MAX)));
    CHECK(is_valid(t(0, t(INT64_MIN), t(INT64_MAX))));
    CHECK(!is_valid(t(INT64_MIN, t(INT64_MIN))));
    CHECK(!is_valid(t(INT64_MAX, nullptr, t(INT64_MAX))));
}

TEST("random trees match an in-order walk") {
    std::mt19937 rng(23);
    int valid = 0;
    for (int round = 0; round < 5000; ++round) {
        Pool t;
        TreeNode* root = nullptr;
        for (auto n = rng() % 8; n > 0; --n) {  // insert properly, then sometimes damage one key
            const auto key = static_cast<std::int64_t>(rng() % 30);
            TreeNode** at = &root;
            while (*at && (*at)->key != key) at = key < (*at)->key ? &(*at)->left : &(*at)->right;
            if (!*at) *at = t(key);
        }
        if (root && rng() % 2) t.nodes[rng() % t.nodes.size()].key = static_cast<std::int64_t>(rng() % 30);
        std::vector<std::int64_t> keys;
        in_order(root, keys);
        bool want = true;
        for (std::size_t i = 1; i < keys.size(); ++i) want = want && keys[i - 1] < keys[i];
        valid += want;
        CHECK_MSG(is_valid(root) == want, "wrong for the tree with in-order keys " + jh::show(keys));
    }
    CHECK(valid > 1000 && valid < 4500);
}

TEST("10,000 levels") {
    Pool t;
    TreeNode* root = nullptr;
    for (int i = 0; i < 10'000; ++i) root = t(i, root);
    CHECK(is_valid(root));
    t.nodes.front().key = 9'999;
    CHECK(!is_valid(root));
}
