#pragma once
#include <cstdint>

struct TreeNode {
    std::int64_t key;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
};

// low and high are the nearest ancestors that limit this subtree, or null for no limit.
inline bool in_range(const TreeNode* node, const TreeNode* low, const TreeNode* high) {
    if (!node) return true;
    if (low && node->key <= low->key) return false;
    if (high && node->key >= high->key) return false;
    return in_range(node->left, low, node) && in_range(node->right, node, high);
}

inline bool is_valid(const TreeNode* root) { return in_range(root, nullptr, nullptr); }
