A modern core can add two numbers in about 0.25 ns. Fetching one of those numbers from main memory takes around 100 ns, which is time for several hundred additions. So the speed of a loop is often decided by where its data is, not by how much arithmetic it does. This lesson explains the layers in between, and the few habits that make code fast on all of them.

## Why there are layers

Memory can be large, or fast, but not both. Main memory (DRAM) holds gigabytes, but it's slow. The CPU therefore keeps copies of recently used data in small, fast memories on the chip, called **caches**. There are usually three levels, each larger and slower than the last.

| Level | Typical size | Approximate time | In cycles at 4 GHz |
|---|---|---|---|
| Register | 16 general registers | none | 0 |
| L1 data cache | 32 to 48 KiB per core | 1 ns | 4 to 5 |
| L2 cache | 1 to 2 MiB per core | 3 to 4 ns | about 14 |
| L3 cache | tens of MiB, shared | 10 to 25 ns | 40 to 100 |
| Main memory | gigabytes | 70 to 130 ns | 300 to 500 |

These are rough figures for recent x86-64 processors. Learn the shape: **1, 4, 20, 100 nanoseconds**. A read that finds its data in a cache is a **hit**, and one that doesn't is a **miss**. A miss goes on to the next level down.

Here's a real measurement, from a Zen 5 laptop with 48 KiB of L1, 1 MiB of L2 and 16 MiB of L3. The program followed a random chain of pointers through blocks of growing size:

```
block size     16 KiB   128 KiB   512 KiB   8 MiB   32 MiB   256 MiB
time per read   1.0 ns   3.0 ns    3.4 ns   28 ns   112 ns    131 ns
```

You can see each cache run out. The program is a loop of `i = next[i]`. Each read needs the result of the last, so nothing can overlap, and the time per step is the true **latency**. You'll build that chain in a drill.

## Memory moves in lines

The CPU never fetches one byte. It fetches a **cache line**, which is 64 bytes on x86-64. If you read one `int`, its 15 neighbours come with it.

That gives you the first rule. **Use everything on the line you paid for.** This is called **spatial locality**. Its partner is **temporal locality**: data that you used recently is probably still in a cache, so finish with it before you move on.

Take a scan over a million 64-byte structs that reads one 8-byte price from each. It loads a million lines and uses an eighth of what it loads. Put the prices in an array of their own, and it loads 125,000 lines.

## Order matters more than work

A matrix stored row by row is one long array. These loops do the same additions:

```cpp
for (int r = 0; r < n; ++r)          // along the rows
    for (int c = 0; c < n; ++c) sum += m[r * n + c];

for (int c = 0; c < n; ++c)          // down the columns
    for (int r = 0; r < n; ++r) sum += m[r * n + c];
```

Along a row, one line supplies 16 `int`s. Down a column, each step lands `n * 4` bytes further on, so each needs a different line. By the time you come back for the next column, a large matrix has pushed those lines out again. With `n = 4096`, the column version took 21 times as long on the laptop above.

Swapping the loops, called **loop interchange**, is the cheapest optimisation there is. When you need both directions at once, as in a transpose, work in small square tiles that fit in L1. That's **blocking**.

## The prefetcher

The hardware watches your misses. If they follow a simple pattern, such as one line after the next, it fetches ahead of you. This is the **prefetcher**, and it's why a scan through a huge array runs far faster than 100 ns per line.

It can't guess a random pattern, and it can't follow pointers. So these three have very different costs per element, although all of them read memory once per element:

1. **Sequential array:** the prefetcher hides nearly all of the latency.
2. **Random indices that you know in advance:** no prefetching, but the core can have many misses in flight at the same time, so they overlap.
3. **Linked list:** the next address is inside the node you're waiting for. Every miss is paid in full.

This is why `std::vector` beats `std::list` even for many jobs where a list does fewer steps.

## Latency and bandwidth

**Latency** is the time for one read. **Bandwidth** is how many bytes per second arrive once they're flowing. A scan is limited by bandwidth, and a pointer chase by latency. Buying faster memory mostly improves the first. Name the one that limits you before you try to fix it.

## Estimating the average

If you know how often each level misses, you can estimate the average cost of a read:

```
average = L1 time + L1 miss rate * (L2 time + L2 miss rate * (memory time ...))
```

Say L1 takes 1 ns, 10% of reads miss it, and those cost 100 ns more. The average is 1 + 0.1 * 100 = 11 ns. A 90% hit rate sounds good, yet the misses are over 90% of the time.

## Common mistakes

- **Counting operations and ignoring misses.** O(log n) steps through a tree of scattered nodes can lose to a linear scan of a small array.
- **Testing with small data.** Everything fits in L1, so every layout looks equally good. Test at the real size, with other work running in between.
- **Forgetting the cold path.** Code that runs once a minute finds its data, and its instructions, evicted. An order path that takes 300 ns in a benchmark can take microseconds in production.
- **Using `std::list` or `std::map` by habit** in a hot path, when the data would fit in a sorted array.

## In an interview

You'll be asked for the latency numbers, or shown a slow loop and asked why. Say what the access pattern is, how much of each line it uses, and whether the misses can overlap.

A good answer sounds like this: "It walks down the columns of a row-major matrix, so it uses 4 bytes of every 64-byte line. I'd swap the loops, so that each line supplies 16 values and the prefetcher can help."
