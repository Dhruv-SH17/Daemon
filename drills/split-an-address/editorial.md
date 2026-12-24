Everything follows from the number of sets: `size / (ways * line)`. For 48 KiB, 12 ways and 64-byte lines, that's 64 sets, so 6 bits of offset, 6 bits of set, and the rest is the tag.

Forgetting the ways is the classic slip. It gives 768 "sets" here, which isn't even a power of two.

With 64 sets of 64-byte lines, the offset and set together use bits 0 to 11, which is exactly the offset within a 4 KiB page. That's no accident: L1 can choose the set before the address has been translated.
