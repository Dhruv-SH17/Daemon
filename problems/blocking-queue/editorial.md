## Approach

One mutex guards the deque and the `closed_` flag. There are two condition variables, because threads wait for two different things: producers wait for space, and consumers wait for an item.

Each operation has the same shape:

1. Lock, then wait until the state allows progress **or** the queue is closed.
2. Decide what happened. `push` checks `closed_`. `pop` checks for an empty queue, not for `closed_`, which is what makes draining work.
3. Change the state, unlock, and notify one thread of the other kind.

## Why the wait must be a loop

`wait(lock, predicate)` is shorthand for `while (!predicate()) wait(lock);`. An `if` fails for two reasons:

- **Stolen wakeups.** A notified thread must take the mutex again before it can run. Another thread may get there first and take the item. The tests arrange exactly this.
- **Spurious wakeups.** The standard allows `wait` to return without a notification.

## Which notify, and when

- `push` and `pop` each make room for one thread, so `notify_one` is enough. This only works because each condition variable has one kind of waiter. If both kinds shared one, `notify_one` could wake a producer when only a consumer can proceed. The wakeup is then lost, and everyone may sleep forever.
- `close` changes the outcome for every waiter, so it needs `notify_all` on both.
- Notifying after unlocking means that the woken thread doesn't immediately block on the mutex. Notifying while holding it is also correct.

The flag must be set while holding the mutex, even if it's atomic. Otherwise it can change after a waiter has evaluated its predicate but before it goes to sleep. The notification then arrives too early, and that thread misses it.

## Complexity

`push` and `pop` are O(1), and memory is O(capacity). An uncontended operation costs a mutex lock and unlock, typically tens of nanoseconds. If a thread has to sleep and be woken, expect microseconds.

`std::deque` allocates in blocks as items pass through it. If that matters, use a ring buffer allocated once in the constructor.

## Follow-up questions

- **Why does `pop` return an optional instead of using an output parameter?** It needs no default-constructible `T`, and the caller can't confuse "closed" with a real value. It also combines "is there an item?" with "take it". Separate `empty()` and `pop()` calls would race.
- **How would you add a timeout?** Use `wait_for` or `wait_until` with the same predicate. They return the predicate's value, so `false` means that the time ran out. Prefer a steady clock, which isn't affected by changes to the system time.
- **What if moving `T` can throw?** Here the item is moved out before `pop_front`, so a throwing move leaves it in the queue, though possibly in a moved-from state.
- **Could you use semaphores?** Yes: count free slots and filled slots, with a mutex around the deque. Closing is harder, because you must release enough permits to wake every waiter.
- **When would you replace it?** When the latency of a sleeping thread is too high and you can spare a core to poll. With one producer and one consumer, use an SPSC ring buffer.
