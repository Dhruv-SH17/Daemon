Let `prefix[j]` be the sum of the first `j` fills. The stretch from `i` to `j` sums to `prefix[j] - prefix[i]`. So at each `j`, count the earlier prefixes equal to `prefix[j] - target`.

The map starts with one zero, for the empty prefix. Without it, you miss every stretch that begins at the first fill.

A sliding window doesn't work here. It relies on the sum growing when the window grows, and negative fills break that.

**Complexity:** O(n) expected time, O(n) space.

**Say it aloud:** "The values can be negative, so a window isn't monotonic. I'll use prefix sums and a hash map instead."
