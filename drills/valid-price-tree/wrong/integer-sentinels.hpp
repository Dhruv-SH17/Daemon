#pragma once
#include <cstdint>

struct TreeNode {
    std::int64_t key;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
};

inline bool in_range(const TreeNode* node, std::int64_t low, std::int64_t high) {
    if (!node) return true;
    if (node->key <= low || node->key >= high) return false;
    return in_range(node->left, low, node->key) && in_range(node->right, node->key, high);
}

inline bool is_valid(const TreeNode* root) { return in_range(root, INT64_MIN, INT64_MAX); }
