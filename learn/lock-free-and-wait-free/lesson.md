If a thread is descheduled while it holds a lock, everyone who needs the lock waits, perhaps for milliseconds. Lock-free code removes that risk: no thread can stop the others by stopping itself. That's the real reason trading systems use it. It doesn't always make the average faster, but it does cut the worst case.

You need [Atomics and memory ordering](/learn/atomics-and-ordering) first.

## Progress guarantees

These terms have exact meanings. Learn them, because people often use them loosely.

| Guarantee | Promise | Example |
|---|---|---|
| **Blocking** | None. One stopped thread can stop everyone | Any mutex or spinlock |
| **Obstruction-free** | A thread finishes if it runs alone for long enough | Some transactional memory |
| **Lock-free** | At any time, *some* thread finishes in a finite number of steps | A compare-and-swap loop |
| **Wait-free** | *Every* thread finishes in a bounded number of its own steps | A single `fetch_add` on x86-64 |

Each one includes those above it, except blocking, which promises nothing.

Here's the test: **pause any thread, at any point, for ever. Can the others still finish?** If they can't, the code isn't lock-free, even if there's no mutex in it. A spinlock built from atomics is blocking.

"Lock-free" doesn't mean that *your* thread makes progress. In a loop that others keep winning, you can retry any number of times.

## Compare-and-swap

**Compare-and-swap** (CAS) means: "if the value is still what I saw, replace it. Otherwise tell me what it is now." Nearly all lock-free code is this loop:

```cpp
T seen = shared.load();
T next;
do {
    next = f(seen);                                   // decide, from what I saw
} while (!shared.compare_exchange_weak(seen, next));  // publish, if it's still true
```

When a CAS fails, it's because another thread's CAS succeeded (or because `weak` may fail for no reason on some CPUs, such as older ARM). So somebody always makes progress, which is why the loop is lock-free. No thread has a limit on its own retries, which is why it isn't wait-free.

Two rules keep the loop correct:

- **Work out everything again after a failure.** The decision was based on a value that's now out of date.
- **Don't publish anything until the CAS succeeds.** `f` may run many times.

If one instruction does the job, use it. `fetch_add` and `exchange` can't fail, so there's nothing to retry.

## Building with one word

A CAS covers one word, 64 bits, or 128 with `cmpxchg16b` on x86-64. If two facts must change together, either:

- **pack them** into one word, such as a quantity and a flag, or an index and a version, or
- **put them behind a pointer**. Build a new object privately, then swing the pointer to it. Readers see all the old version or all the new one.

A **Treiber stack** push shows the second idea:

```cpp
void push(Node* n) {
    n->next = head.load(std::memory_order_relaxed);
    while (!head.compare_exchange_weak(n->next, n,
               std::memory_order_release, std::memory_order_relaxed)) {}
}
```

The node is private until the CAS succeeds, and then it's visible to everyone, complete. The `release` publishes its contents.

`pop` looks just as short, but it reads `head->next` from a node that another thread might be removing. That raises two harder problems, which [ABA and memory reclamation](/learn/aba-and-reclamation) covers.

## Avoiding the contest

A CAS loop is lock-free, but under heavy contention it's slow. All the cores fight over one cache line, and most of the attempts are wasted. The best designs avoid the contest:

- **One writer for each variable.** In a queue with one producer and one consumer, each index has a single writer. There's no CAS, only loads and stores, and `try_push` and `try_pop` are wait-free. This is why such systems are built from [SPSC queues](/problems/spsc-queue).
- **Take everything at once.** A consumer that does `head.exchange(nullptr)` detaches a whole list in one step.
- **Swap ownership.** In a triple buffer, writer and reader each own a buffer, and swap it with a spare by one `exchange`. Both sides are wait-free.
- **Split it up.** Give each thread its own counter, on its own cache line, and add them up when somebody asks.

## What it costs

These are rough figures for a current x86-64 server:

| Operation | Time |
|---|---|
| Atomic read-modify-write, line already in this core's cache | about 5 ns |
| The same, with the line in another core's cache | about 40 to 100 ns, more across sockets |
| Lock and unlock a free mutex | about 10 to 25 ns |
| Sleep on a contended mutex, then wake | several microseconds |

So a free mutex costs about the same as two atomic operations. Lock-free code wins when there's contention, or when the worst case matters. It isn't a way to make quiet code faster.

## Common mistakes

- **Calling something lock-free because it has no mutex.** Ask what happens if a thread stops in the middle. A queue whose producer claims a slot, then fills it, isn't strictly lock-free: if that producer stops in between, consumers can't get past the slot. Many well-known MPMC queues work this way, and are still very good.
- **Assuming `std::atomic<T>` is lock-free.** For a large `T` it uses a hidden lock. Check `std::atomic<T>::is_always_lock_free`.
- **Two atomics for one invariant.** There's always a moment between the two operations.
- **Subtract, check, then undo.** Other threads see the intermediate value. Use a CAS that decides first.
- **Starting with lock-free.** Write the mutex version, measure it, then decide.

## In an interview

You may be asked: "What's the difference between lock-free and wait-free?" Give the definitions, then an example of each: a CAS loop and a `fetch_add`. Then expect: "Is lock-free faster?" Say that it's about guaranteed progress and the worst case, and that a free mutex is often just as quick.

A good sentence is: "A failed compare-exchange means that another thread succeeded, so the system as a whole always moves forward, though this one thread might not."
