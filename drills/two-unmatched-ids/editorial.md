Exclusive or (XOR) of a value with itself is 0, and order doesn't matter. So combining every ID cancels the pairs, and leaves `a ^ b`.

That mixes the two answers together. Any bit set in it is a bit where `a` and `b` differ. Split the IDs by that bit: each pair lands in one group together, and `a` and `b` land in different groups. XOR one group and its unmatched ID is left.

`x & (~x + 1)` isolates the lowest set bit. It's the same as `x & -x`, and works because negating flips every bit above the lowest one.

**Complexity:** O(n) time and O(1) memory, with no branches that depend on hashing. In real reconciliation work, use a hash map: it also copes with IDs that appear three times, which silently break this.
