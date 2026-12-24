## Prerequisites

**What you should already know**

- Doubly linked lists, and why removal is O(1) when you hold the node
- Bitmaps, and `std::countr_zero`
- How a priority queue could solve this, and what each operation would cost

**What to study first**

- [Timing wheels](https://blog.acolyer.org/2015/11/23/hashed-and-hierarchical-timing-wheels/), a summary of the original paper. It describes the design, so skip it if you'd like to work it out yourself
- Writing numbers in other bases, such as base 64
- Re-entrancy: what can go wrong when a callback changes the structure that is calling it
- In Daemon: problems 6, Bit Toolkit and Price Level Bitmap, then 12, Fixed-Capacity Object Pool

## Task

A gateway has timers everywhere: heartbeats, order acknowledgement timeouts, throttle resets. Most are cancelled before they fire. Implement a timer queue in which scheduling and cancelling take constant time.

```cpp
class TimerWheel {
public:
    using Callback = std::function<void()>;
    using TimerId = std::uint64_t;

    explicit TimerWheel(std::uint64_t start = 0);

    TimerId schedule(std::uint64_t delay, Callback cb);
    bool cancel(TimerId id);
    std::size_t advance(std::uint64_t target);

    std::uint64_t now() const;
    std::size_t size() const;   // number of pending timers
};
```

Time is a count of ticks, and starts at `start`. It only moves when you call `advance`.

## The structure

A **timer wheel** is an array of slots, where each slot holds the timers for one tick. One wheel covering every possible delay would be far too big, so a hierarchical wheel uses several levels. With 64 slots per level, a slot on level 0 covers 1 tick, on level 1 it covers 64 ticks, on level 2 it covers 4096, and so on. When time reaches a slot on a higher level, its timers are moved down to lower levels. That is called **cascading**.

## Requirements

**schedule and cancel**

- `schedule` sets a timer for `now() + delay` and returns its id. A delay of 0 counts as 1, so `schedule` never makes a timer due at the current tick.
- `cancel` returns `true` if the timer was pending, and it then never fires. Otherwise it returns `false` and changes nothing.
- An id is never reused, so an old id can't cancel a newer timer.
- Both take O(1) time (amortised, where storage grows). `std::map`, `std::set` and heaps are not allowed.

**advance**

- `advance(target)` fires every timer whose deadline is at or before `target`, moves `now()` to `target`, and returns the number fired. If `target` is before `now()`, it does nothing and returns 0.
- Timers fire in order of deadline. Timers with **equal deadlines fire in the order they were scheduled**, no matter how long their delays were.
- It must skip idle time. With only a few timers pending, advancing by a year of nanoseconds must be quick.

**Callbacks**

- While a callback runs, `now()` is that timer's deadline, and the timer is no longer pending: `size()` doesn't count it, and cancelling it returns `false`.
- A callback may call `schedule`, `cancel`, `now` and `size`. A new timer fires within the same `advance` if its deadline is at or before `target`. Cancelling a timer due at the same tick works if it hasn't fired yet.
- A callback, with everything it captured, is destroyed by the time the call that cancelled or fired it returns.

## Constraints

- Any 64-bit deadline is possible, but `now() + delay` never overflows.
- You can assume fewer than 2³² timers are pending at once, and that one storage slot isn't reused 2³² times.
- Callbacks don't throw, call `advance`, or destroy the wheel. Single-threaded.

## Example

```cpp
TimerWheel w;
w.schedule(100, [] { std::puts("first"); });
w.advance(90);
w.schedule(10, [] { std::puts("second"); });  // also due at tick 100
w.advance(99);                                // returns 0
w.advance(100);                               // returns 2: "first", then "second"
```

## Why this matters

Event loops and kernels use timer wheels because a heap costs O(log n) per operation, and removing from the middle of one needs extra bookkeeping. The exercise combines several things interviewers like: a careful invariant, intrusive lists, stable handles, and code that must stay correct when a callback changes the structure you're iterating over.
