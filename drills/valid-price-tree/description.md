## Task

A price index is a binary search tree. After a crash you need to check that it's still in order.

```cpp
struct TreeNode {
    std::int64_t key;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
};

bool is_valid(const TreeNode* root);
```

## Requirements

- In a valid tree, each node's key is strictly greater than **every** key in its left subtree, and strictly less than every key in its right subtree.
- An empty tree is valid.
- A key can be any 64-bit integer, including the smallest and the largest.
- O(n). The tree is up to 10,000 levels deep, so recursion is fine.

## Example

```cpp
//     5
//    / \
//   3   8
//      / \
//     4   9     invalid: 4 is in the right subtree of 5
```
