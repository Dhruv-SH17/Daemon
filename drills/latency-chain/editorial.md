Sattolo's algorithm is a Fisher-Yates shuffle with one change: `j` is chosen from the slots strictly **below** `i`, never `i` itself. Starting from the identity, that always gives a single cycle. An ordinary shuffle gives several cycles, and you could spend the whole benchmark going round a short one that fits in L1.

Shuffling a list of slots and linking them in that order works too. It takes a second array, but it's easier to explain.

In a real benchmark, put each index in its own 64-byte struct, so that every step touches a new line. Time several million steps and divide, and use the final index so that the compiler can't delete the loop. Repeat with growing `n`, and the time per step jumps each time the chain outgrows a cache level.

**Say it aloud:** "Each address comes from the previous load, so the CPU can't overlap them. That measures latency, not bandwidth."
