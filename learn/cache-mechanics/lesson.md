You know that a cache keeps copies of recent lines. But how does it find one in about a nanosecond, and how does it choose what to throw away? The answers explain a real performance trap, in which a program touches only a few kilobytes and still misses constantly. Simulating a cache is also a good coding question, because it's small and full of edge cases.

This lesson builds on [The memory hierarchy](/learn/memory-hierarchy).

## Finding a line

Memory is divided into lines of 64 bytes. The **line number** of an address is `address / 64`, and the rest, `address % 64`, is the **offset** within the line.

The simplest cache is an array of slots. A line can go in just one of them: slot `line_number % slots`. That's a **direct-mapped** cache. Finding a line means looking in one place.

Many lines share each slot, so the cache must record which one is there now. It stores the rest of the line number, called the **tag**, and a **valid** bit that says whether the slot holds anything at all.

The trouble is obvious. If a program alternates between two lines that share a slot, each one evicts the other, and every access misses, even though the rest of the cache is empty.

## Sets and ways

Real caches give each line a choice. The slots are grouped into **sets**, and each set has several **ways**. A line must go in one particular set, but it can use any way in it. The hardware compares the tags of all the ways at once.

```
size  =  sets * ways * line size
```

Take a 48 KiB L1 with 12 ways and 64-byte lines. It has 49152 / (12 * 64) = **64 sets**. An address then splits into three parts, from the top bits to the bottom:

```
| tag (the rest) | set (6 bits: 6 to 11) | offset (6 bits: 0 to 5) |
```

For the address `0x12345`:

```
offset = 0x12345 % 64          = 5
line   = 0x12345 / 64          = 1165
set    = 1165 % 64             = 13
tag    = 1165 / 64             = 18  (0x12)
```

Work through that by hand until it's quick. Because line size and set count are powers of two, the hardware doesn't divide. It just picks out bits.

A cache with a single set, in which a line can go anywhere, is **fully associative**. It has no conflicts, but comparing every tag is too slow and power-hungry for thousands of lines.

## Choosing a victim

When a set is full, something has to go. The textbook policy is **least recently used** (LRU): evict the line that has gone unused for longest. Real processors use cheaper approximations, but LRU is the one to assume in an interview.

Here's a set with 2 ways, and lines A, B and C that all map to it:

| Access | Result | Set afterwards (most recent first) |
|---|---|---|
| A | miss | A |
| B | miss | B A |
| A | **hit** | A B |
| C | miss, evicts B | C A |
| B | miss, evicts A | B C |

LRU has a famous weak spot. If you loop over 3 lines in a 2-way set, the line that you need next is always the one just thrown out. The hit rate isn't two thirds, it's **zero**.

## Three kinds of miss

- **Compulsory:** the first ever use of a line. Only prefetching helps.
- **Capacity:** the program uses more data than the cache holds. Use less, or work in blocks.
- **Conflict:** there's room in the cache, but not in that set. Change the layout.

## The power-of-two trap

With 64 sets, the set number is bits 6 to 11 of the address. Two addresses that are 4096 bytes apart have the same bits 6 to 11, so they're in the **same set**.

Now walk down a column of a matrix whose rows are 4096 bytes. Every element falls in one set. That column can only use 12 lines of the L1, or 768 bytes out of 48 KiB. The same happens with an array of page-aligned objects when you read the first field of each.

The cures are to avoid large power-of-two strides, to pad each row by a line, or to gather the fields that you need into one dense array.

## Writes

Most caches today are **write-back**. A write changes only the cached copy and marks the line **dirty**. The new data goes to the next level when the line is evicted. The alternative, **write-through**, sends every write on at once, which is simpler but uses far more bandwidth.

They're also usually **write-allocate**: a write that misses loads the line first, because you're only changing part of it. So filling a large array costs a read *and* a write for each line, unless you use special non-temporal stores that bypass the cache.

## Common mistakes

- **Forgetting the ways** when you work out the number of sets. Size divided by line size gives lines, not sets.
- **Forgetting the valid bit** in a simulator. Slots that start as zero look as if they hold line 0.
- **Not refreshing the order on a hit.** That's first in, first out (FIFO), not LRU.
- **Assuming that small data always fits.** What matters is how it spreads over the sets.

## In an interview

You may be asked to split an address, to trace a few accesses by hand, or to write the simulator. For the code, start by saying: "Sets are size over ways times line size. I'll store a tag, a valid bit and a last-used time for each way, and scan the ways of one set."

If someone describes a loop that's slow at 4096 bytes per step but fine at 4160, say: "Those addresses share a set, so they're conflict misses. Only as many lines as there are ways can stay in the cache."
