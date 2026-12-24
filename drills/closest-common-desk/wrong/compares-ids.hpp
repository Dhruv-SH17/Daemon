#pragma once
struct Desk {
    int id;
    Desk* left = nullptr;
    Desk* right = nullptr;
};

// Returns a or b if only one is in this subtree, their common desk if both are, or null if neither is.
inline const Desk* common_desk(const Desk* root, const Desk* a, const Desk* b) {
    if (!root || root->id == a->id || root->id == b->id) return root;
    const Desk* left = common_desk(root->left, a, b);
    const Desk* right = common_desk(root->right, a, b);
    if (left && right) return root;  // one on each side, so they meet here
    return left ? left : right;
}
