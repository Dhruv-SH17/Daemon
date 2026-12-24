## Task

A double free has corrupted an allocator's free list: following it may go round for ever. Return the first node of the loop, or null if the list ends normally.

```cpp
struct Node {
    int id;
    Node* next;
};

Node* loop_start(Node* head);
```

## Requirements

- The first node of the loop is the first node you'd visit twice when walking from `head`.
- `head` can be null.
- O(n) time and O(1) extra memory. You can't trust the heap, so containers, `new` and `malloc` aren't allowed.
- Don't modify the list, or rely on `id` or on addresses being in any order.

## Example

```cpp
// 0 -> 1 -> 2 -> 3 -> 1 ...   returns node 1
```
