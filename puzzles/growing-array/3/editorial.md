First say how bad it is now. When a new block has just been started, it's as big as everything before it, so half of the memory is empty. The other design from last time, with two blocks, is no better. If you used blocks of one size, little room is empty, but the list of blocks grows in step with n, as you'll see below. Any plan that makes the next block a fixed fraction of n wastes a fixed fraction of n.

**So make the blocks small.** Try 32 elements in each. The empty room is never more than 31. But a million elements need 31,250 blocks, and the list of blocks has a pointer for each, at 8 bytes. The list has become the waste, and it grows in step with n. Larger blocks shorten the list, but waste more when there are only a few elements. No fixed size is right for every n.

**Two kinds of waste.** With b elements in a block:

- the last block can have about b empty places;
- the list has n / b entries.

Make b larger, and the first grows and the second shrinks. They're equal when b = n / b, so b = √n. Then both are about √n, and it can't be much better than that.

**But n keeps growing**, and changing the size of every block would mean moving everything. So let the sizes creep up instead. The first block holds 1, the next 2, then 3, and so on. After k blocks there's room for 1 + 2 + ... + k = k(k + 1) / 2 elements, which is about k²/2. Turn that round: with n elements there are about √(2n) blocks, and the last one holds about √(2n). Both kinds of waste stay in balance, and no element ever moves.

**Finding element i.** Block k starts at index k(k + 1) / 2. We want the largest k where that's no more than i. Solving k² + k = 2i gives k = (√(8i + 1) - 1) / 2, rounded down. A `double` has about 16 digits, so the result can fall on the wrong side of a whole number once i is very large. Check the answer against the start of the block and of the next one, and correct it by one. Then there's nothing to worry about.

The numbers for a million elements of 16 bytes:

| | Empty room | List of blocks | Total waste, in elements |
|---|---|---|---|
| Blocks that double | Up to 1,000,000 | 64 pointers in the object | Up to 1,000,000 |
| Blocks of 32 | Up to 31 | 31,250 pointers, more while it grows | 16,000 or more |
| Blocks of 1, 2, 3... | Up to 1,414 | 1,414 pointers, up to three times that while it grows | Under 4,000 |

**What isn't free.** The list is a `std::vector` of pointers, so now and then it copies itself. That's about 1,400 pointers for a million elements, in one unbroken copy, so a microsecond or less. You should bring it up yourself. If it mattered, the list could be carried over a few entries at a time, as in the last part. Also, each block has a few bytes of the allocator's own in front of it, which the test doesn't count and which hurt most while blocks are tiny.

**If you carried elements over slowly in the last part**, that design has to go: while it moves house, it holds two full-sized blocks. Blocks that stay put were the better base for this change.

**Say it aloud:** "Empty room wants small blocks, and the list wants few of them. They balance at √n, so the block size should grow like √n, and 1, 2, 3, 4 does that without moving anything."

**A likely follow-up: can you avoid the square root?** Yes. Use sizes that are powers of two, and use each size several times: one block of 1, one of 2, two of 2, two of 4, four of 4, four of 8, and so on. The block then comes from the bits of i + 1, as before. It's a known structure, sometimes called a resizable array in optimal space.

**Another: what about `pop_back`?** Free the last block when it becomes empty, but not at once. If the array sits right at the edge of a block, a push and a pop in turn would allocate and free every time. Keep one empty block as a spare, and free it only when a second one becomes empty. The list has to shrink as well: halve it when it's a quarter full, not half, for the same reason.
