Two decisions make this manageable. First, turn the 32-bit numbers into 64-bit offsets on the way in, so wrapping is dealt with on one line. Second, keep the map free of overlaps, so delivery is a simple loop from the front.

`store` does the real work. It starts after any earlier entry that covers `begin`, then alternates between filling a hole and skipping an entry. Each piece inserted is new, so `buffered_` is easy to keep right.

A shorter version is to insert the whole segment, keep the longer one when two start at the same place, and trim overlaps on delivery. It delivers the right bytes, but its memory can grow with retransmissions, and counting the bytes held becomes harder.

## Follow-up questions

- **How would you bound the memory?** A real receiver advertises a window, and drops bytes beyond it. A fixed ring of bytes plus a bitmap then replaces the map.
- **How does the stream begin and end?** `SYN` and `FIN` each use up one sequence number, so data starts at the initial number plus 1.
- **What if overlapping copies differ?** That's a known way to fool intrusion detection systems. Each operating system has its own rule for which copy wins.

**Say it aloud:** "I convert to 64-bit offsets, trim what's delivered, keep only new bytes in non-overlapping ranges, and drain from the front."
