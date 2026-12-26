Look at what's in the way. The free pieces can't be joined because there are held blocks between them. So move the held blocks. Why couldn't you before? Because `allocate` returned an address, and the caller may have stored it anywhere. Moving a block would leave them reading somebody else's bytes. No cleverness in choosing the space gets round that: whatever rule you use, some order of releases leaves gaps that nothing fits.

So the real fault is in the interface: it promised that **a block stays where it was put**. A **handle** takes that promise away. The caller holds a number, you hold the only record of where the block is, and you're free to change it between calls.

**What gets simpler.** Once blocks can move, most of the last part isn't needed. There's no search for a gap, no splitting and no joining. Hand out space from the top, as in part 1. On release, only note that the block has gone. When the top reaches the end, slide every held block down to the start, and all the free space is in one piece at the end. This is called **compaction**.

**Three places to be careful.**

- **Order.** Move the block with the lowest address first. Going in table order can put a block on top of one that hasn't moved yet. It works until table order and address order differ, which happens as soon as a slot is used a second time.
- **Overlap.** A block of 500 bytes that moves down by 16 overlaps its old place. `memcpy` doesn't allow that. `memmove` does.
- **Old handles.** The table has few places, so they're used again. If a handle is only a position in the table, a released handle starts working again as soon as someone else gets that place. Give each place a **generation**, a counter that goes up each time it's used, and put it in the handle. A different generation means that the handle is dead. Use 32 bits: 16 would come back round after 65,536 uses. One 64-bit count of every allocation works too: store the whole handle in the slot and compare it.

| | Cost |
|---|---|
| `get` | O(1): one table entry and one comparison |
| `release` | O(1) |
| `allocate` | A look through the table, and sometimes a sort of the held blocks and up to 4 KB of copying |

The pause for compaction is a few microseconds at most on a PC, because the buffer is tiny. With gigabytes it would be a real problem, and you'd move a little at a time.

**If you wrote an earlier part differently.** A design that kept its records in a table, not in headers, has less to change now. If you kept the headers, you can walk the buffer from the start to compact it, which gives you the right order for free. Each header then needs to say which table entry to correct.

**What the callers pay.** Each access goes through the table. An address goes stale at the next `allocate` or `release`, and nothing stops a caller from keeping one too long. Only plain data can live there, since an object that holds a pointer into itself breaks when its bytes move.

**Say it aloud:** "The gaps are stuck because I promised that blocks don't move. With handles I can take that promise back, slide everything together, and correct one table."

**A likely follow-up: what if a caller needs the address to stay put for a while**, say because hardware is writing to it? Add `pin` and `unpin`, and treat pinned blocks as walls when compacting. The guarantee about total space is then lost.

**Another: could a type with a destructor live there?** Yes, if you know its type. You'd move-construct it at the new place and destroy the old one, for example through a function pointer stored with the block. If the old and new places overlap, it has to go by way of a temporary.
