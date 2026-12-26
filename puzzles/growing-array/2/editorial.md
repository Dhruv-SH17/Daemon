Start by naming the slow call. It's the push that finds the block full. With a million elements it moves a million. At a nanosecond or more each, that's over a millisecond, and the order that caused it waits.

**Fixes that don't work.** A larger growth factor makes the slow call rarer, not faster. Reserving room in advance works only if you know how much you'll need, and nobody said that you do.

**Ask why the old elements move at all.** They were fine where they were. They move only because we wanted one unbroken block. Nobody asked for that: callers use an index and never see the memory. So when the block is full, leave it alone, and get another block for the *new* elements.

**How big should the new block be?** If all blocks have the same size, the list of blocks grows with n, and then that list has the same problem. If each new block is as big as everything before it, about 30 blocks hold a billion elements. A fixed array of 64 pointers is enough for ever.

**Finding element i.** The blocks have room for 1, 2, 4, 8 and so on:

```
block 0: index 0
block 1: index 1 2
block 2: index 3 4 5 6
block 3: index 7 8 9 10 11 12 13 14
```

Block k starts at index 2^k - 1. Add 1 to the index, and it starts at 2^k. So write i + 1 in binary: the position of the top bit is the block, and the rest is the place inside it. Index 9 gives 10, which is 1010: block 3, place 2. That's a few instructions, with no loop.

Now each push makes one move, always.

**The other good answer** keeps one block, but moves house slowly. When it's full, get one twice as big and keep both. On each push, put the new element in the new block and carry an old one or two across. With n elements in the old block, there are n more pushes before the new one is full, so carrying one each time is just enough. `operator[]` checks whether the element has been carried over yet. The elements end up side by side, which is kinder to the cache when you read them in order. The cost is one or two extra moves on each push. A new block that's less than twice the size needs more than one each time, which is an easy thing to get wrong.

| | Blocks that double | Carrying a few |
|---|---|---|
| Moves in one push | 1 | 2 or 3 |
| Indexing | Find the top bit | One comparison |
| Side by side in memory | Within a block | Almost always |

**What we haven't counted.** A large allocation can be slow too. The system may hand over the memory page by page, as each is first touched, and each page costs something like a tenth of a microsecond to a microsecond. That's spread over many pushes, but it's there. Say so.

**Say it aloud:** "The average is fine, but one call pays for all the others. Nothing says the old elements have to move, so I'll leave them, and add a block for the new ones."

**A likely follow-up: what if callers do need one unbroken block**, for example to pass to a C function? Then the elements have to move at some point, so carry them a few at a time. Or reserve a huge range of addresses at the start with `mmap`, and let the system fill in memory as it's used. Then nothing ever moves.
