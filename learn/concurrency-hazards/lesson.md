Locks fix data races, and bring problems of their own. A program can stop for ever, or keep running and get nowhere. These bugs are rare in testing and expensive in production, so interviewers like to ask how you'd rule them out by design.

This lesson uses mutexes and condition variables. They're covered in [Mutexes and condition variables](/learn/mutexes-and-condition-variables).

## Deadlock

A **deadlock** is a group of threads that each wait for something another one holds.

```cpp
// Thread 1: transfer(A, B)      Thread 2: transfer(B, A)
lock(A.mutex);                   lock(B.mutex);
lock(B.mutex);  // waits         lock(A.mutex);  // waits, for ever
```

It needs four conditions at once, known as the **Coffman conditions**. Break any one and deadlock is impossible.

| Condition | Meaning | How to break it |
|---|---|---|
| Mutual exclusion | Only one thread can hold the resource | Don't share it, or use lock-free code |
| Hold and wait | A thread holds one while it waits for another | Take all the locks at once |
| No preemption | Nobody can take a lock away | Use `try_lock`, and let go if it fails |
| Circular wait | The waiting forms a cycle | Always lock in one global order |

Two answers cover nearly all real code:

- **`std::scoped_lock lock(a.mutex, b.mutex);`** locks several mutexes safely, whatever order you name them in.
- **A lock order.** Give every lock a rank, such as an account id or a level in the design, and always take them in that order. Use this when the locks are taken in different places.

One thread is enough for a deadlock, too. Locking a `std::mutex` that you already hold is undefined behaviour, and in practice it usually hangs. It happens when a public function that locks calls another that locks. A `std::recursive_mutex` hides the symptom. It's better to split out private helpers that expect the lock to be held.

A deadlock doesn't need mutexes either. Two threads that `join` each other, or a pool task that waits for another task in the same full pool, form the same cycle.

## Livelock

In a **livelock**, threads keep running but make no progress. Picture two people in a corridor who both step aside, the same way, again and again.

```cpp
std::unique_lock a(m1, std::defer_lock);
std::unique_lock b(m2, std::defer_lock);
for (;;) {
    a.lock();
    if (b.try_lock()) break;   // holds both
    a.unlock();                // let go, and try again
}
```

If another thread does the same with the mutexes swapped, both can take their first, fail on the second, let go and repeat in step. Fix it with a **random or growing delay** before each retry, or with a lock order, which avoids the retry altogether.

## Starvation

**Starvation** is when the system makes progress but one thread doesn't.

- Most locks are **unfair**. A running thread can take a lock again before a sleeping one has woken. `std::mutex` makes no promise about order.
- With a simple reader-writer lock, overlapping readers can keep a writer out for ever. Giving writers priority reverses the problem.

A **fair** lock, such as a ticket lock, serves threads in order of arrival. The price is throughput. The next thread in line may be asleep, and everyone waits while it wakes.

## Priority inversion

**Priority inversion** is when a high-priority thread waits for a low-priority one:

1. Low takes a lock.
2. High wakes, wants the lock, and waits.
3. Medium wakes. It doesn't need the lock, but it outranks Low, so it runs instead.

High is now waiting for Medium, which has nothing to do with it, for as long as Medium cares to run. This made the Mars Pathfinder lander reset itself again and again in 1997.

The usual fix is **priority inheritance**: while High waits, Low runs at High's priority, so Medium can't interrupt it. On Linux you ask for it with the `PTHREAD_PRIO_INHERIT` mutex attribute. `std::mutex` has no option for it. Better still, never share a lock between a critical thread and an unimportant one.

A **spinlock** under real-time scheduling is worse. If High spins on the same core that Low needs, Low may never run to release the lock.

## Lost and spurious wakeups

A **lost wakeup** is a notification that arrives just before the thread goes to sleep.

```
waiter: checks ready, sees false
setter:                            ready = true; notify_one();
waiter: goes to sleep, for ever
```

It happens when the setter changes the state **without holding the mutex**. Making `ready` atomic doesn't help, because the gap is between the check and the sleep. Change the state under the mutex and the gap closes: `wait` releases the mutex and sleeps in one step.

A **spurious wakeup** is the opposite: a thread wakes with no notification. Always wait in a loop, or with a predicate.

Notifying the **wrong** thread looks just like a lost wakeup. If several threads wait on one condition variable for different things, `notify_one` may choose one that can't continue.

## Convoys

If a thread is descheduled while it holds a popular lock, everyone queues behind it, and the queue may last long after it comes back. This is a **lock convoy**. It shows up as a high rate of context switches with little work done. Hold locks for less time, or split them so that threads want different ones.

## Finding them

- **It hangs now:** attach `gdb -p <pid>` and run `thread apply all bt`. Two threads inside a lock function, each waiting for a mutex the other holds, is your cycle.
- **It might hang one day:** ThreadSanitizer reports locks taken in opposite orders, even if the run didn't hang.
- **It's busy but slow:** look at context switches with `perf stat` or `pidstat -w`.

## Common mistakes

- **Calling unknown code with a lock held.** A callback may take another lock, or call you back.
- **Ordering locks in most places.** One function that ignores the order is enough.
- **Fixing a hang with a timeout.** That turns a deadlock into a slow, rare failure.
- **Adding `sleep` until the hang goes away.** The gap is still there.

## In an interview

"What is a deadlock, and how do you prevent it?" is one of the most common questions there is. Name the four conditions, then say which one your solution breaks. Expect follow-ups on livelock and starvation. Deadlocked threads are blocked, livelocked threads are busy, and a starved thread is unlucky while others move on.

A good sentence is: "I'd give the locks a global order, which removes circular wait, and where two are needed at the same point I'd use `std::scoped_lock`."
