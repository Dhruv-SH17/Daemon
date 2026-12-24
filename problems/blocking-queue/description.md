## Prerequisites

**What you should already know**

- How to start and join threads
- `std::mutex`, `std::lock_guard` and `std::unique_lock`
- What a deadlock is

**What to study first**

- [`std::condition_variable`](https://en.cppreference.com/w/cpp/thread/condition_variable), including why you wait with a predicate
- [Spurious wake-ups](https://en.wikipedia.org/wiki/Spurious_wakeup)
- [The producer-consumer problem](https://en.wikipedia.org/wiki/Producer%E2%80%93consumer_problem)

## Task

Implement a bounded **blocking queue** for any number of producer and consumer threads, using a mutex and condition variables.

```cpp
template <class T>
class BlockingQueue {
public:
    explicit BlockingQueue(std::size_t capacity);
    bool push(T value);      // waits while full; false if closed
    std::optional<T> pop();  // waits while empty; nullopt once closed and empty
    void close();
    std::size_t size() const;
};
```

## Requirements

- `push` waits while the queue is full. It returns `true` once the item is in the queue.
- `pop` waits while the queue is empty. It returns the oldest item.
- `close()` ends the queue's life in an orderly way:
  - Every `push` that starts later returns `false`, and so does every `push` that is waiting. Their items aren't added.
  - Items already in the queue can still be popped.
  - Once the queue is closed and empty, every `pop` returns `std::nullopt`, including those already waiting.
  - Calling `close()` again does nothing.
- The queue never holds more than `capacity` items.
- Waiting threads sleep. They don't use the CPU. The tests measure this.
- Every member function can be called from any thread at any time, except the constructor and destructor.

## Constraints

- `capacity` is at least 1.
- `T` is movable. It may be move-only, and may have no default constructor.
- Items one producer pushes are popped in the order it pushed them.
- No thread is still using the queue when it is destroyed.

## Example

```cpp
BlockingQueue<int> q(4);
q.push(1);  // true
q.push(2);  // true
q.close();
q.push(3);  // false: closed
q.pop();    // 1
q.pop();    // 2
q.pop();    // nullopt: closed and drained
```

## Why this matters

This is the standard way to connect threads away from the critical path: persisting trades, sending reports, handing work to a risk calculation. Bounding the queue gives you backpressure, so a slow consumer slows its producers down instead of exhausting memory.

It is a classic interview exercise because each part can go wrong quietly: waiting without a loop, waking the wrong thread, or losing data at shutdown. A common follow-up is to compare it with a lock-free queue.
