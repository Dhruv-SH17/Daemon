#pragma once
struct Desk {
    int id;
    Desk* left = nullptr;
    Desk* right = nullptr;
};

inline const Desk* common_desk(const Desk* root, const Desk* a, const Desk* b) {
    if (!root) return nullptr;
    const Desk* left = common_desk(root->left, a, b);
    const Desk* right = common_desk(root->right, a, b);
    if (left && right) return root;
    if (left || right) return left ? left : right;  // BUG: ignores that root itself may be a or b
    return root == a || root == b ? root : nullptr;
}
