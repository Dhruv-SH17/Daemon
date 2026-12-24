## Prerequisites

**What you should already know**

- How a singly linked list works as a stack
- `compare_exchange_weak`, and how to write a retry loop with it
- Release-acquire ordering

**What to study first**

- [The ABA problem](https://en.wikipedia.org/wiki/ABA_problem)
- [The Treiber stack](https://en.wikipedia.org/wiki/Treiber_stack)
- Why freeing a node is hard in lock-free code: another thread may still be reading it
- In Daemon: problems 12, Fixed-Capacity Object Pool, then 32, Bounded MPMC Queue

## Task

Implement a **lock-free stack** for any number of threads. It takes its nodes from a fixed pool, and is safe against the **ABA problem**.

```cpp
template <class T, std::size_t Capacity>
class LockFreeStack {
public:
    bool try_push(const T& value);  // any thread
    bool try_pop(T& out);           // any thread
};
```

In a Treiber stack, a pop reads the head and the head's `next`, then uses a compare-and-swap (CAS) to replace the head. The ABA problem is that the CAS only checks that the head has the *same value* as before. In between, other threads may have popped that node, changed the list, and pushed the same node back. The CAS then succeeds, and installs a `next` that is out of date.

To prevent this, refer to nodes by 32-bit index, and pack the index with a 32-bit **version tag** into one 64-bit atomic. Change the tag whenever the head changes.

## Requirements

- `try_push` returns `false`, and changes nothing, when all `Capacity` nodes are in use.
- `try_pop` returns `false`, and leaves `out` untouched, when the stack is empty.
- Each item pushed is popped exactly once. With one thread, items come out in LIFO order.
- Nodes are reused. A stack must support any number of pushes and pops, as long as it never holds more than `Capacity` items at once.
- The stack never allocates memory after construction.

A node counts as in use from the moment a push takes it until the pop that removes it has returned. So a push may report full while a pop is still in progress.

## Constraints

- `Capacity` is at least 1 and fits in 32 bits.
- `T` is default-constructible and copyable, and copying it doesn't throw.
- Mutexes and semaphores are not allowed.
- Use 64-bit atomics, not 128-bit ones.
- Use the weakest memory orders that are correct. Don't use `atomic_thread_fence`, because ThreadSanitizer doesn't support it.

## Example

```cpp
LockFreeStack<int, 2> s;
s.try_push(1);  // true
s.try_push(2);  // true
s.try_push(3);  // false: both nodes are in use
int x;
s.try_pop(x);   // true, x == 2
s.try_push(4);  // true: reuses the node
```

## Why this matters

Low-latency systems often allocate orders and messages from fixed pools. When several threads allocate and free, the pool's free list is exactly this stack. LIFO order also helps performance, because the node freed last is probably still in the cache.

ABA is a favourite interview topic. Many candidates can define it, but fewer can show an interleaving that breaks a real structure, and then fix it.
