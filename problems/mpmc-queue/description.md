## Prerequisites

**What you should already know**

- How a lock-free queue with one producer and one consumer works
- Release-acquire ordering
- Why two producers can't both simply write to the next slot

**What to study first**

- [`compare_exchange_weak`](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange), and how to write a retry loop with it
- [Compare-and-swap](https://en.wikipedia.org/wiki/Compare-and-swap)
- [Non-blocking algorithms](https://en.wikipedia.org/wiki/Non-blocking_algorithm): the difference between lock-free and wait-free
- In Daemon: problem 16, Lock-Free SPSC Queue

## Task

Implement a bounded queue for any number of producer threads and any number of consumer threads, using atomics and no locks. Give each slot a **sequence number** that says whose turn it is to use that slot.

```cpp
template <class T, std::size_t Capacity>
class MpmcQueue {
public:
    bool try_push(const T& value);  // any thread
    bool try_pop(T& out);           // any thread
};
```

## Requirements

- `try_push` returns `false`, and changes nothing, when the queue is full.
- `try_pop` returns `false`, and leaves `out` untouched, when the queue is empty.
- Each item pushed is popped exactly once.
- Items come out in the order in which producers claimed their positions. So any one consumer sees the items of any one producer in the order they were pushed.
- All `Capacity` slots are usable.
- The queue never allocates memory after construction.

When other threads are in the middle of a call, a push may report full because the slot it needs is still being read, and a pop may report empty because the slot it needs is still being written. When no other call is in progress, both answers must be exact.

## Constraints

- `Capacity` is a power of two, and at least 2.
- `T` is default-constructible and copyable, and copying it doesn't throw.
- Mutexes and semaphores are not allowed.
- Use the weakest memory orders that are correct. Don't use `atomic_thread_fence`, because ThreadSanitizer doesn't support it.
- The push and pop positions must not share a cache line. The tests check that the object is at least 128 bytes.

The tests report throughput next to that of the same queue protected by a mutex. That figure is for information, and doesn't affect the result.

## Example

```cpp
MpmcQueue<int, 2> q;
q.try_push(1);  // true
q.try_push(2);  // true
q.try_push(3);  // false: full
int x;
q.try_pop(x);   // true, x == 1
q.try_push(4);  // true: slot 0 is used again
```

## Why this matters

Several strategy threads may feed several order gateways, or a pool of workers may share one source of work. Once there are two producers, the SPSC approach breaks: they race for the same slot, and a consumer can't tell from the tail alone whether a claimed slot has been written yet.

Interviewers use this problem to see whether you can separate **claiming** a slot from **publishing** it, justify each memory order, and say honestly what "lock-free" does and doesn't mean here.
