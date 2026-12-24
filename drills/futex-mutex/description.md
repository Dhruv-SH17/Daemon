## Task

Write a mutex from one 32-bit atomic and the Linux `futex` system call.

```cpp
class FutexLock {
public:
    void lock();
    bool try_lock();
    void unlock();   // called only by the thread that holds the lock
};
```

A futex ("fast user-space mutex") is an integer in your memory that the kernel can put threads to sleep on:

```cpp
// Sleeps only if *addr still equals expected. May also return early for no reason.
syscall(SYS_futex, addr, FUTEX_WAIT_PRIVATE, expected, nullptr, nullptr, 0);
// Wakes up to n of the threads that are sleeping on addr.
syscall(SYS_futex, addr, FUTEX_WAKE_PRIVATE, n, nullptr, nullptr, 0);
```

## Requirements

- Only one thread holds the lock at a time, and `unlock` publishes its writes to the next holder.
- **Without contention, `lock` and `unlock` make no system call.** The tests count them.
- A thread that has to wait sleeps. It may spin briefly first, for a few microseconds at most.
- No wake-up is ever lost: if threads are waiting and the lock is released, one of them gets it.
- Fairness isn't required. Don't use the standard library's locks, semaphores or atomic `wait`.

## Example

```cpp
FutexLock m;
m.lock();       // one atomic instruction
m.try_lock();   // false
m.unlock();     // one atomic instruction
```
