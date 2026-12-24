#pragma once
#include <cstdint>

struct TreeNode {
    std::int64_t key;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
};

inline bool is_valid(const TreeNode* root) {
    return root != nullptr;  // TODO
}
