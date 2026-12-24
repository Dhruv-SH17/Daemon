## Task

A compare-and-swap (CAS) on a plain pointer can't tell that the pointer changed and then changed back. Pack a 16-bit **version** next to the pointer, and write the `pop` that uses it.

```cpp
struct Node {
    int value = 0;
    std::atomic<Node*> next{nullptr};
};

// The pointer is in the low 48 bits, the version in the high 16.
std::uint64_t pack(Node* p, std::uint16_t version);
Node*         pointer(std::uint64_t word);
std::uint16_t version(std::uint64_t word);

// Replaces the pointer with p, and adds 1 to the version, if head still equals expected.
bool swing(std::atomic<std::uint64_t>& head, std::uint64_t expected, Node* p);

void  push(std::atomic<std::uint64_t>& head, Node* node);
Node* pop(std::atomic<std::uint64_t>& head);   // nullptr if empty
```

## Requirements

- `pack`, `pointer` and `version` undo each other for every version and every pointer, including `nullptr`.
- **Every** successful change to `head` adds 1 to the version. After 65,535 it goes back to 0, and the pointer isn't affected.
- `swing` fails if `head` has changed since `expected` was read, even if it holds the same pointer again. It doesn't fail when `head` equals `expected`.
- `push` and `pop` work from any number of threads, without locks. Use `swing` or your own loop.

Assume x86-64 Linux user space with 48-bit addresses. Nodes are never freed while the stack is in use.

## Example

```cpp
std::atomic<std::uint64_t> head{0};
Node a, b;
push(head, &a);                     // version 1
std::uint64_t old = head.load();
pop(head);                          // version 2
push(head, &a);                     // version 3: &a is at the head again
swing(head, old, &b);               // false: the version gives it away
```
