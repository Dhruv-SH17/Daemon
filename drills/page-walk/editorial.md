All four levels do the same thing, so use one loop. The walk ends at the last level or at a huge entry, and in both cases the page is `1 << shift` bytes. That gives the offset mask with no special cases.

Mask the entry with **both** ends in mind. The high bits hold flags such as no-execute (bit 63), and the low bits hold present, writable and so on.

This is why a TLB miss hurts: up to four dependent memory reads before the real one. It also shows two benefits of a 2 MiB page. The walk is one step shorter, and one TLB entry covers 512 times as much memory.

**Say it aloud:** "Four levels, nine bits each, plus twelve bits of offset. A huge page just stops the walk early and keeps more bits as the offset."
