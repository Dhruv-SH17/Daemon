## Task

A firm's risk hierarchy is a binary tree. Two desks breach a limit together, and the alert should go to the lowest desk that has both beneath it.

```cpp
struct Desk {
    int id;
    Desk* left = nullptr;
    Desk* right = nullptr;
};

const Desk* common_desk(const Desk* root, const Desk* a, const Desk* b);
```

## Requirements

- `a` and `b` are both in the tree. They can be the same desk.
- A desk counts as being beneath itself, so if `a` is an ancestor of `b`, the answer is `a`.
- The tree isn't a search tree: `id`s are in no order, and can repeat. Compare pointers.
- There are no parent pointers. Use O(n) time. The tree is up to 10,000 levels deep.

## Example

```cpp
//       1
//      / \
//     2   3
//    / \
//   4   5
// common_desk(1, 4, 5) is 2, and common_desk(1, 2, 5) is 2
```
