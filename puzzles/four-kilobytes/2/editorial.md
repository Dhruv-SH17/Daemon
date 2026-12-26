Start from what `release` is missing. It has an address and needs a size. Somebody knew the size: `allocate` did. There's nowhere to keep it but the buffer, and it must be findable from the address alone. So write it **just before the address you return**. `release` steps back 16 bytes and reads it.

That note, the **header**, turns out to be worth more than expected. If every block starts with its length, free blocks included, then the next block starts at `at + length`. The whole buffer can be walked from one end to the other, with no table and no pointers.

- `allocate` walks until it meets a free block that's long enough. It **splits** the block if there's some left over.
- `release` marks the block as free.

**Why that isn't enough.** Take thirty small blocks and release them all. Every byte is free, but as thirty small pieces, and a request for 4,000 bytes fails. Free neighbours must become one block again.

The first fix most people try is to look at the next block on release and absorb it if it's free. Release the first block and then the second, and it doesn't work: the free one is *before*, and a header only tells you the way forward. You can then:

- walk from the start to find the block before;
- store the length at the end of each block too, so that a neighbour can look back;
- or leave it, and join free neighbours while `allocate` is walking past them anyway.

The solution does the last one. A walk that joins everything it passes can't miss a pair, whatever order they were released in.

**The bytes.** A header needs 5 bytes and gets 16, because the caller's address must be a multiple of 16. It's read and written with `memcpy`. The caller's own objects have lived in those bytes, so treating them as a `Header` through a cast pointer would be asking for trouble.

| | Cost |
|---|---|
| `allocate` | O(blocks), and there are never more than 256 |
| `release` | O(1) |
| Each block | 16 bytes, plus up to 15 of rounding |

Another good answer uses two bitmaps, with a bit for each 16 bytes: one marks what's in use, the other where blocks start. That's 64 bytes in all, and free neighbours need no joining, because a run of zeros is a run of zeros.

**Say it aloud:** "The size goes in a header just before the block. That also lets me walk the buffer, so I join free neighbours during the walk."

**A likely follow-up: how would a real heap do it?** It can't walk millions of blocks. It keeps lists of free blocks, grouped by size, with the links stored inside the free blocks. It also records enough at the end of a free block for its neighbour to find the start.

**Another: what if someone writes past the end of their block?** They overwrite the next header, and the walk goes somewhere random. A debug build can put a known pattern in the spare header bytes, and check it.
