Each core has its own L1 and L2 caches. If two cores hold a copy of the same line and one of them writes to it, the other copy is out of date. The hardware has to stop that, and the way it does so sets the price of every lock, atomic and queue you'll write.

This lesson uses the idea of a cache line from [The memory hierarchy](/learn/memory-hierarchy).

## The rule

For any one cache line, at any moment, there is either:

- **one core that may write** to it, or
- **any number of cores that may only read** it.

That's all that coherency is. To write to a line, a core must first get everyone else to give up their copies. The hardware does this for you, on ordinary variables as well as atomics. You can't turn it off.

## MESI

The usual way to explain it is a protocol called **MESI**, after the four states that a line can have in each core's cache:

| State | Meaning | May this core write? |
|---|---|---|
| **Modified** | The only copy, and it's newer than memory | Yes, at once |
| **Exclusive** | The only copy, and it matches memory | Yes, and it silently becomes Modified |
| **Shared** | Other cores may have copies too | Not until they've been invalidated |
| **Invalid** | No usable copy | Must fetch the line first |

Follow one line through two cores:

```
                      core 0      core 1
start                 Invalid     Invalid
core 0 reads          Exclusive   Invalid
core 0 writes         Modified    Invalid     no message needed
core 1 reads          Shared      Shared      core 0 supplies the new data
core 1 writes         Invalid     Modified    core 0's copy is invalidated
core 0 reads          Shared      Shared      a miss: core 1 supplies the data
```

Real processors add a state or two. Intel uses MESIF and AMD uses MOESI. The extra states save some traffic, but the reasoning is the same.

## What it costs

A write to a line that you already own costs about the same as any L1 access. If another core has the line, you wait for a message to reach it and for the data to come back. That's roughly 50 to 100 ns between cores on many server chips, and more between sockets.

On a Zen 5 laptop, two threads that passed a flag back and forth took 74 ns per round trip, which is two transfers of the line. At 5 GHz, that's time for well over a thousand simple instructions.

So a shared counter doesn't get faster with more threads. Every `fetch_add` needs the line in the Modified state, and only one core can have that at a time. The threads take turns, plus the cost of moving the line each time. This is called **contention**, or **true sharing**: the threads really do want the same data.

## False sharing

Coherency works on whole lines. It doesn't know which bytes you use.

```cpp
struct Stats {
    std::atomic<std::uint64_t> received;   // written by thread 1
    std::atomic<std::uint64_t> sent;       // written by thread 2
};
```

These two never touch the same variable. But both are on one 64-byte line, so each write takes the line away from the other core. That's **false sharing**. The program is correct, and slow for no visible reason. In a test on the same laptop, each increment took 4 ns with the counters on separate lines, and 11 ns when they shared one. On a server with cores further apart, the gap is often much larger.

The fix is to give each its own line:

```cpp
struct Stats {
    alignas(64) std::atomic<std::uint64_t> received;
    alignas(64) std::atomic<std::uint64_t> sent;
};
static_assert(sizeof(Stats) == 128);
```

`alignas(64)` makes a member start on a 64-byte boundary. The second one forces the size up too, so nothing that follows the struct can share its last line.

It also happens when only one side writes. A read-only setting beside a busy counter is evicted from every reader's cache each time that the counter changes. Keep data that's read by many away from data that's written often.

## Designing for coherency

1. **Don't share.** Give each thread its own data, and combine the results at the end.
2. **If you must share, have one writer.** A single producer that owns an index needs no `fetch_add`.
3. **Write less often.** Check before you write: a loop that keeps trying to `exchange` a lock takes the line each time, while one that waits with a plain load lets all the waiters share it. That's the idea behind the [spinlock](/problems/spinlock) problem.
4. **Cache the other side's value.** In an [SPSC queue](/problems/spsc-queue), each side keeps its own copy of the other's index, and only rereads it when it seems to be out of space or data.

## What coherency doesn't give you

Coherency keeps **each single line** consistent. It doesn't make `count++` atomic, because that's a read, an add and a write, and another core can get in between. It doesn't promise that writes to *different* variables are seen in order either. That's the job of [memory ordering](/learn/atomics-and-ordering). And a value that the compiler keeps in a register never reaches the cache at all.

## Common mistakes

- **Padding without aligning.** 56 bytes of padding keeps two counters 64 bytes apart, but if the struct doesn't start on a boundary, its ends can share lines with something else.
- **An array of per-thread values with no padding.** `int totals[8]` is only 32 bytes, so it's usually on a single line. It's the most common form of this bug.
- **Padding everything.** Each pad uses up cache space. Only separate data that different threads write often.

## In an interview

"What's false sharing, and how would you find it?" is a likely question. Say: "Two threads write to different variables on the same cache line, so the line bounces between their cores. I'd suspect it if adding threads makes independent work slower. `perf c2c` shows which lines are contested. The fix is to align each one to its own line, or to keep the value in a local variable and write it once at the end."
