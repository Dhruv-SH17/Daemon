## Approach

`exchange(true)` writes `true` and returns the old value in one atomic step. If the old value was `false`, this thread took the lock.

Retrying the exchange in a loop is a plain test-and-set lock. It's correct, but slow under contention. An atomic read-modify-write needs the cache line in an exclusive state, even when it changes nothing useful, so waiters keep pulling the line away from each other and from the holder.

Test-and-test-and-set adds an inner loop of ordinary loads. All waiters can then hold the line in the shared state, and spin on their own copy with no coherence traffic. When the holder unlocks, their copies are invalidated, they reload, see `false`, and try the exchange again.

We timed a chain of dependent loads from the lock's own cache line with four waiters on a Zen 5 laptop. With this solution a load took about 1.2 ns, the same as with no waiters. With plain test-and-set it was typically 8 to 35 ns.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| `exchange` in `lock` and `try_lock` | acquire | Pairs with the last unlock, so the critical section sees the previous holder's writes, and can't move above the acquisition |
| Load in the waiting loop | relaxed | It's only a hint. The exchange that follows does the synchronising |
| Store in `unlock` | release | Publishes the critical section's writes, which can't move below it |

On x86 the release store is an ordinary `mov`, and `xchg` is a full barrier whatever order you ask for. A relaxed `unlock` would therefore often appear to work there. ThreadSanitizer still reports it, because it checks the C++ rules and not the hardware.

## The pause hint

`_mm_pause()` does three things in a spin loop. It slows the loop, which saves power. It leaves more execution resources to the other hardware thread on the core. It also helps to avoid the memory-order pipeline flush that can happen when the awaited line finally changes. Its cost varies: roughly 10 cycles on older Intel cores, and about 140 from Skylake on. The ARM equivalents are `yield` and `isb`.

## Why `try_lock` loads first

It saves an exclusive request when the lock is obviously held, which matters if callers poll it. A plain exchange would also be correct. `compare_exchange_weak` would not meet the specification, as it may fail spuriously on some architectures.

## Complexity

Uncontended, `lock` is one atomic read-modify-write and `unlock` is one store. When the lock is released, every waiter reloads the line and may attempt an exchange, so a handover among `n` waiters causes O(n) coherence traffic.

## Follow-up questions

- **When is a spinlock the wrong choice?** When threads can outnumber cores. If the holder is descheduled, waiters burn whole time slices waiting for a thread that isn't running. A real-time priority waiter on the holder's core can even stop it from ever running again. `std::mutex` is the better default, and usually takes no system call when uncontended.
- **How would you make it fair?** Use a ticket lock: `fetch_add` takes a number, and each thread waits until the "now serving" counter reaches it. A descheduled waiter then holds up everyone behind it.
- **How do you stop all waiters spinning on one line?** Use a queue lock such as MCS, where each waiter spins on its own node, and a handover touches only one of them.
- **Should the lock share a cache line with the data it protects?** With little contention, yes: taking the lock also fetches the data. With heavy contention, waiters disturb the holder's writes to that line, so separate them.
- **Why not `volatile bool`?** `volatile` gives neither atomicity nor ordering between threads. It's a data race, and so undefined behaviour.
