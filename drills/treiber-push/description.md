## Task

Write the push half of a **Treiber stack**: a linked list that any number of threads can push to without locks. The caller owns the nodes, so you allocate nothing.

```cpp
struct Node {
    int value = 0;
    Node* next = nullptr;
};

void push(std::atomic<Node*>& head, Node* node);
void push_chain(std::atomic<Node*>& head, Node* first, Node* last);
```

## Requirements

- `push` makes `node` the new head, followed by everything that was there before.
- `push_chain` does the same for a chain that's already linked from `first` to `last`. The whole chain appears **at once and in order**, with nobody else's nodes in between.
- No node is ever lost, whatever other threads push at the same time.
- A thread that loads `head` with `acquire` can read every node it reaches.
- No locks. Name the memory orders and don't use `seq_cst`.

Nothing is popped while threads are pushing.

## Example

```cpp
std::atomic<Node*> head{nullptr};
Node a{1}, b{2};
push(head, &a);
push(head, &b);
// head -> b -> a -> nullptr
```
