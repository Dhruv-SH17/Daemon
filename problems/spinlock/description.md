## Prerequisites

**What you should already know**

- How to use `std::thread` and `std::lock_guard`
- What a data race is
- That each core has its own cache, and that writing to a line takes it away from other cores

**What to study first**

- [`std::atomic`](https://en.cppreference.com/w/cpp/atomic/atomic), especially `exchange`
- [Release-acquire ordering](https://en.cppreference.com/w/cpp/atomic/memory_order#Release-Acquire_ordering)
- [Cache coherence](https://en.wikipedia.org/wiki/Cache_coherence), to see why waiting can be expensive for other threads
- [The Lockable requirements](https://en.cppreference.com/w/cpp/named_req/Lockable)

## Task

Write a **spinlock**: a lock whose waiters loop in user space instead of going to sleep in the kernel. Use the test-and-test-and-set design, described below.

```cpp
class Spinlock {
public:
    void lock() noexcept;      // returns once the calling thread holds the lock
    bool try_lock() noexcept;  // one attempt, never waits
    void unlock() noexcept;    // called only by the holder
};
```

## Requirements

- At most one thread holds the lock at a time.
- It works with `std::lock_guard`, `std::unique_lock` and `std::scoped_lock`.
- Everything a thread wrote while holding the lock is visible to the next thread that acquires it, through either `lock` or `try_lock`.
- `try_lock` returns `true` whenever the lock is free and no other thread is competing for it. It mustn't fail spuriously. If it returns `false`, the lock is unchanged.
- While `lock` waits, it only **reads** the lock. It may attempt an atomic write when it arrives, and again each time it sees the lock free. The tests check this by making the lock's memory read-only while threads wait.
- The waiting loop gives the CPU a pause hint (`_mm_pause()` on x86). The tests can't check this one, so check it yourself.

## Constraints

- Use the weakest memory orders that are correct.
- `sizeof(Spinlock)` is at most 8 bytes, so that it can be embedded in other structures.
- Copying is disabled.
- Don't use mutexes, semaphores, `pthread` locks, or atomic `wait`.
- The lock doesn't need to be fair or recursive.

## Example

```cpp
Spinlock lock;
lock.try_lock();  // true
lock.try_lock();  // false: already held
lock.unlock();

{
    std::lock_guard guard(lock);
    // critical section
}   // unlocked here
```

## Why this matters

When a critical section is a few dozen nanoseconds long and every thread has its own core, sleeping and waking can cost far more than the wait itself. Low-latency systems therefore use spinlocks for short, rarely contended sections.

In interviews this small class opens up a lot of ground: acquire and release, cache coherence, what the pause instruction does, and when a spinlock is the wrong choice.
