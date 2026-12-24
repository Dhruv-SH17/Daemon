## Prerequisites

**What you should already know**

- `std::mutex` and `std::condition_variable`, and why you wait with a predicate
- What a reader-writer lock is for

**What to study first**

- [`std::condition_variable::wait_for`](https://en.cppreference.com/w/cpp/thread/condition_variable/wait_for), and what it returns
- [`std::shared_mutex`](https://en.cppreference.com/w/cpp/thread/shared_mutex), whose interface this lock follows
- In Daemon: the lesson [Mutexes and condition variables](/learn/mutexes-and-condition-variables) and its drill, Simple Reader-Writer Lock, then problem 15, Bounded Blocking Queue

## Task

Write a **reader-writer lock** that gives priority to writers. Many readers can be inside together, or one writer alone. As soon as a writer is waiting, new readers queue behind it.

```cpp
class WriterPriorityLock {
public:
    void lock();                 // writer
    bool try_lock();
    template <class Rep, class Period>
    bool try_lock_for(const std::chrono::duration<Rep, Period>& timeout);
    void unlock();

    void lock_shared();          // reader
    bool try_lock_shared();
    void unlock_shared();

    void downgrade();            // the writer becomes a reader
};
```

## Requirements

**Who gets in**

- While a writer is inside, nobody else is.
- A reader enters if no writer is inside **and none is waiting**.
- When the lock becomes free, a waiting writer goes before any waiting reader. Waiting writers may go in any order.
- When no writer is inside or waiting, **all** waiting readers go in.

**Without waiting for the lock**

- `try_lock` returns `true` if nobody is inside and no other thread is competing. It returns `false` if anyone is inside.
- `try_lock_shared` returns `false` if a writer is inside or waiting. Otherwise it returns `true`.

**With a time limit**

- `try_lock_for` waits like `lock`, but gives up and returns `false` after `timeout`. While it waits, it's a waiting writer like any other.
- Once it gives up, it's **as if it had never waited**. Readers that only it was holding back go in without delay.

**Downgrade**

- `downgrade` is called by the writer inside. It turns the write lock into a read lock without ever releasing it, so no other writer can get in between. It never waits for other threads to leave.
- Waiting readers then go in, unless a writer is waiting.
- The thread later calls `unlock_shared`.

**In general**

- A thread sees everything written by the writers that were inside before it.
- Waiting threads sleep. They don't use the CPU.
- It works with `std::unique_lock`, `std::shared_lock` and `std::lock_guard`.

## Constraints

- Threads release exactly what they hold. No thread locks twice, not even as a reader.
- No thread is using the lock when it's destroyed.
- Copying is disabled.

## Example

```cpp
WriterPriorityLock lock;
lock.lock_shared();        // one reader inside
lock.try_lock_shared();    // true: a second reader
lock.try_lock();           // false: readers are inside

// Another thread calls lock() and has to wait. Now:
lock.try_lock_shared();    // false: a writer is waiting
```

## Why this matters

Reference data, risk limits and routing tables are read all day and changed now and then. With a simple reader-writer lock, readers that keep overlapping can keep the writer out for ever, so an urgent limit change never lands. Priority for writers fixes that, and creates the opposite risk, which interviewers will ask about.

It's a good test of condition variables, because there are several states, two groups of waiters, and quiet ways to leave a thread asleep. The timed lock contains the subtlest of them.
