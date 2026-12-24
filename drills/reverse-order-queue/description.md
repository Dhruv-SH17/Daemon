## Task

Reverse a singly linked list in place, and return its new first node.

```cpp
struct Node {
    int id;
    Node* next;
};

Node* reverse(Node* head);
```

## Requirements

- Rewire the existing nodes. Don't change any `id`, allocate, or free.
- `head` can be null, and then the result is too.
- O(n) time and O(1) space. The list can have 1,000,000 nodes, so recursion would overflow the stack.

## Example

```cpp
// 1 -> 2 -> 3 becomes 3 -> 2 -> 1
```
