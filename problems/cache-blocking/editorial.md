## Approach

The textbook inner loop reads `b[k * n + j]` for increasing `k`, so it walks down a column. Each read is `n` doubles after the last one. For `n = 512` that's 4096 bytes, which has three costs:

- Every read is on a new cache line, and only 8 of its 64 bytes get used.
- Every read is on a new 4 KiB page, which puts pressure on the TLB (the cache of address translations).
- With a stride that is a power of two, all the reads map to the same few cache sets. They evict each other even though most of the cache is unused.

**Reorder the loops.** In the order i-k-j, `x = a[i][k]` is fixed in the inner loop, which becomes

```cpp
for (std::size_t j = 0; j < n; ++j) c[i * n + j] += x * b[k * n + j];
```

Both arrays are now read in order. Each cache line is used in full, and the hardware prefetcher can load the next one in time. It's also easy to vectorise, because each `j` is independent. In the textbook loop every addition depends on the one before.

**Add blocking.** For each row of `a`, i-k-j still reads the whole of `b`. Once `b` is too big for the cache, each pass fetches it again. Blocking works on one tile of `b` at a time, and uses it for every row of `a` before moving on. The reference uses 128 x 128 tiles, which take 128 KiB and fit in a typical L2 cache.

## Measured effect

At `n = 512` and `-O2` on the machine this was written on (Zen 5), compared with i-j-k:

| Version | Speed-up |
|---|---|
| j-k-i (inner loop walks down columns of `a` and `c`) | 0.15x |
| Transpose `b` first, then i-j-k | about 2.8x |
| i-k-j | about 6x |
| i-k-j with 128 x 128 tiles | about 6.5x |

At this size `b` takes 2 MiB, so tiles add little. They matter more as the matrices grow.

## Complexity

All versions do n³ multiplications and additions. With cache lines that hold L doubles and a matrix too big for the cache, i-j-k has about n³ cache misses, i-k-j about n³/L, and tiles of side B about n³/(L·B).

## Follow-up questions

- How do you choose the tile size? Work out what must stay in the cache, start at about half the size of the target level, then measure. The best value differs between machines.
- Can the compiler vectorise the i-k-j loop at `-O2`? GCC 12 and later vectorise at `-O2`, but only when it's clearly cheap. Here the length is unknown and `c` might overlap `b`, so expect to need `-O3`, and `__restrict` helps.
- Why can't it vectorise the i-j-k sum? That would add the numbers in a different order, which can change the rounded result. `-ffast-math` allows it.
- What does a real library do? BLAS copies tiles into contiguous buffers, uses hand-written SIMD kernels that keep part of `c` in registers, and blocks for each cache level. In production, call one.
