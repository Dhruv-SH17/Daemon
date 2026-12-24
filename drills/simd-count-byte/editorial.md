Compare, movemask, then work on the bits. This three-step pattern is behind most fast text processing: `popcount` counts matches, `countr_zero` finds the first one, and clearing the lowest bit moves to the next.

Movemask matters because it crosses from the vector registers to the ordinary ones, where the bit instructions are.

An even faster version skips it. A match is `0xFF`, which is -1, so subtracting the comparison from a vector of byte counters counts 32 lanes at once. Those counters overflow after 255 rounds, so they must be added into wider lanes with `_mm256_sad_epu8` before then. Forgetting that is the first wrong solution, which only fails on long inputs.
