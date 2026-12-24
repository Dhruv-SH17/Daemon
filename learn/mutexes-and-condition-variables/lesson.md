Most concurrent code in the world is a mutex, some state, and a condition variable. Once you can write that shape without thinking, a blocking queue, a semaphore or a thread pool is the same few lines with different state. Interviewers know this, so expect to write one.

You need to know what a data race is. If you don't, read [Threads and data races](/learn/threads-and-races) first.

## Mutexes

A **mutex** (mutual exclusion) can be held by one thread at a time. Others that try to lock it wait. The code between lock and unlock is the **critical section**.

```cpp
std::mutex m;
double bid = 0, ask = 0;   // guarded by m

void update(double b, double a) {
    std::lock_guard lock(m);   // locks here
    bid = b;
    ask = a;
}                              // unlocks here, even if something throws
```

Never call `lock` and `unlock` by hand. Use a guard:

| Guard | Use it for |
|---|---|
| `std::lock_guard` | One mutex, for a whole scope |
| `std::scoped_lock` | One mutex or several at once, without deadlock |
| `std::unique_lock` | When you must unlock early, or wait on a condition variable |
| `std::shared_lock` | The reader side of a reader-writer lock |

A mutex also orders memory. Everything a thread did before unlocking is visible to the next thread that locks the same mutex. That's why plain variables are safe inside.

Think of a mutex as protecting an **invariant**, such as "bid is below ask", and not a line of code. Inside the lock you may break the invariant for a moment. Nobody else can see it.

**What it costs.** On current x86-64 hardware, locking and unlocking a free mutex takes roughly 10 to 25 nanoseconds and no system call. If the mutex is taken, the thread may sleep in the kernel. Waking it again typically takes several microseconds. Contention is expensive, not locking.

## Condition variables

A consumer needs an item, but the queue is empty. Looping on the lock would waste a core. A **condition variable** lets the thread sleep until another thread says that something has changed.

```cpp
std::mutex m;
std::condition_variable not_empty;
std::deque<Order> queue;            // guarded by m

void push(Order o) {
    {
        std::lock_guard lock(m);
        queue.push_back(std::move(o));
    }
    not_empty.notify_one();
}

Order pop() {
    std::unique_lock lock(m);
    not_empty.wait(lock, [] { return !queue.empty(); });
    Order o = std::move(queue.front());
    queue.pop_front();
    return o;
}
```

`wait(lock, pred)` means exactly this:

```cpp
while (!pred()) wait(lock);   // unlock and sleep in one step; lock again on waking
```

Each part is there for a reason:

- **The loop.** A thread can wake for no reason, which is called a **spurious wakeup**. Or another consumer may get to the item first. The notification is only a hint, and the predicate is the truth.
- **Unlocking and sleeping in one step.** Otherwise a push could slip in between, and its notification would be lost.
- **The change is made under the mutex.** Even if the predicate reads an atomic, changing it without the lock can fall into the gap between the check and the sleep.

A notification **isn't stored**. If nobody is waiting, it does nothing. That's fine, because a thread that arrives later checks the predicate first.

**One or all?** Use `notify_one` when one change lets one thread continue, and every waiter on that condition variable waits for the same thing. Otherwise use `notify_all`. If in doubt, `notify_all` is slower but correct.

## The recipe

1. List the shared state, and the mutex that guards it.
2. For each kind of waiter, write the condition under which it may continue.
3. Give each different condition its own condition variable.
4. In each function: lock, wait for the condition, change the state, unlock, notify whoever could now continue.

## The other tools

Each of these is that recipe with different state. C++20 has most of them, but you should be able to build them.

| Tool | State | Waits until |
|---|---|---|
| **Semaphore** | number of permits | permits > 0, then takes one |
| **Latch** | a count, used once | the count reaches 0 |
| **Barrier** | a count and a round number | everyone in this round has arrived |
| **Reader-writer lock** | readers inside, writer inside | readers: no writer. Writer: nobody |
| **Future** | an optional result | the result is there |

A **semaphore** has no owner. One thread can acquire and another release, so it can signal as well as limit. A **mutex** has an owner, and only the owner may unlock it.

A **latch** opens once and stays open, for example when all the start-up tasks have finished. A **barrier** closes again behind each group, for example after each step of a simulation.

A **reader-writer lock** (`std::shared_mutex`) allows many readers or one writer. It sounds like an easy win, but each reader still writes to a shared count. For short critical sections it's often no faster than a mutex.

## Common mistakes

- **`if` instead of `while`**, or a `wait` without a predicate.
- **Holding a lock during slow work**, such as I/O or a callback. Copy what you need, unlock, then do the work.
- **One condition variable for two conditions, with `notify_one`.** It can wake a thread of the wrong kind, and then everyone sleeps.
- **Returning a reference to guarded data.** The caller uses it after the lock has gone.
- **Forgetting shutdown.** Threads asleep in `wait` need a `closed` flag in the predicate, and a `notify_all`.
- **`std::unique_lock<std::mutex>(m);`** without a name. If `m` is a member or a global, this declares a new, empty lock *called* `m`. It compiles, and protects nothing.

## In an interview

You may be asked to write a bounded blocking queue. Say the recipe aloud as you go: state, two conditions, two condition variables. Then expect these questions. Why the loop? Why must the lock be held when the state changes? How does it shut down? What if ten thousand threads are waiting?

A good sentence is: "`wait` releases the mutex and sleeps as one step, and I change the state under the same mutex, so no notification can fall between the check and the sleep."
