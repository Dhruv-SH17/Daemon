Pick a **canonical form**: a representation that's identical for everything you want to treat as equal. Here that's the sorted list. Then one hash lookup replaces comparing with every earlier basket.

The separator matters. Without it, `{AB, C}` and `{A, BC}` both become `ABC`. In general, a key built from parts must be reversible, or two different inputs can share it.

**Complexity:** O(S log S) comparisons in the worst case, for S symbols in total, and O(S) space.

An alternative is to add up a random 64-bit hash per symbol. That skips the sort, but two different baskets can then collide, so say so if you suggest it.
