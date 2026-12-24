## Prerequisites

**What you should already know**

- How a circular queue works
- What a data race is, and how to use `std::atomic`
- That memory moves between caches in 64-byte lines

**What to study first**

- [Memory order](https://en.cppreference.com/w/cpp/atomic/memory_order), especially relaxed and release-acquire
- [False sharing](https://en.wikipedia.org/wiki/False_sharing)
- [`alignas`](https://en.cppreference.com/w/cpp/language/alignas), for putting data on separate cache lines
- In Daemon: problems 7, Ring Buffer with Raw Storage, then 14, Test-and-Test-and-Set Spinlock

## Task

Implement a bounded, lock-free queue for exactly **one producer thread and one consumer thread**.

```cpp
template <class T, std::size_t Capacity>
class SpscQueue {
public:
    bool try_push(const T& value);  // producer thread only
    bool try_pop(T& out);           // consumer thread only
    std::size_t size() const;       // approximate when called concurrently
};
```

## Requirements

- `try_push` returns `false`, and changes nothing, when the queue is full.
- `try_pop` returns `false`, and leaves `out` untouched, when the queue is empty.
- Items come out in the order they went in.
- All `Capacity` slots are usable: a queue with capacity 4 holds 4 items.
- The queue never allocates memory after construction.

## Constraints

- `Capacity` is a power of two, and at least 2.
- `T` is default-constructible and copyable.
- Locks and semaphores are not allowed.
- The two indices must not share a cache line. The tests check that the object is at least 128 bytes.

## Example

```cpp
SpscQueue<int, 2> q;
q.try_push(1);  // true
q.try_push(2);  // true
q.try_push(3);  // false: full
int x;
q.try_pop(x);   // true, x == 1
```

## Why this matters

A trading system often runs its feed handler and its strategy on separate pinned cores, connected by a queue like this one. A mutex there could put a thread to sleep in the kernel, which costs microseconds.

It is also one of the most common HFT interview exercises. Expect follow-ups: why is each memory order sufficient, what breaks if you weaken it, and why might a bug only show up on ARM? The judge runs your code under ThreadSanitizer, which detects missing synchronisation even though x86 hardware would hide it.
