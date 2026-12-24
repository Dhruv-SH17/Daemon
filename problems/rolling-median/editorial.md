## Approach

Split the window into two ordered halves. `low_` holds the smaller values and `high_` the larger, with `low_` having the same number or one more. The median is then the top of `low_`, or the average of the two values either side of the split.

Each `add` does three things:

1. If the window is full, remove the oldest price from whichever half holds it.
2. Insert the new price into the half where it belongs.
3. Move one value across if the sizes are out of balance.

A queue of arrivals says which price is the oldest.

## Details that catch people out

- **Repeated prices.** `multiset::erase(value)` removes **every** copy. Use `erase(find(value))`.
- **Which half holds the oldest price?** If it's at or below the largest value in `low_`, there's a copy in `low_`. The copies are interchangeable, so it doesn't matter which one you remove.
- **Rebalance after the removal as well.** Otherwise the halves can drift by two, and `low_` can even become empty while `high_` isn't.
- **Averages.** `(a + b) / 2` in integers loses the .5, and for negative numbers it rounds towards zero.

## Alternatives

| Method | Add | Notes |
|---|---|---|
| Sort the window each time | O(k log k) | Fine for tiny windows |
| Sorted `std::vector` | O(k) | A binary search and a `memmove`. Often fastest up to around a thousand elements |
| Two heaps with lazy deletion | amortised O(log k) | A hash map counts values waiting to be dropped. Quicker than a tree, but harder to get right |
| Two multisets | O(log k) | Easiest to write correctly. Allocates per price, although `extract` avoids it when moving a value |
| Counts per tick, in a Fenwick tree | O(log range) | Good if prices are ticks in a known band. No allocation |

In an interview, two multisets is a sensible first answer. Then mention that the sorted vector wins for small windows, because it's contiguous.

## Complexity

O(log k) per price and O(k) memory.

## Follow-up questions

- How would you give any percentile, not just the median? Keep the split at a different proportion. For arbitrary percentiles on demand, use a tree that stores subtree sizes, or the Fenwick tree.
- How do you avoid allocation? Use a pool allocator for the tree nodes, or the Fenwick tree.
- What if the window is a length of time? Remove in a loop while the oldest is too old, instead of at most one per add.
- What if an approximate answer will do? A histogram with fixed buckets, or a quantile sketch such as t-digest or KLL. Sketches usually can't remove, so you keep one per time slice and merge them.
