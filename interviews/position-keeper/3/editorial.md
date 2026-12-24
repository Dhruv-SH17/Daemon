Each symbol gets a `history`: the position from each time until the next, sorted by time. `position_at` finds the last point at or before the time, with `upper_bound` and one step back.

Adding a fill starts at the end and walks back past anything later. For a fill that arrives in order, the walk is empty. For a late one, it inserts a point and adjusts those after it. Busts and corrections use the same function with the opposite sign, so there's only one place to get this right.

| | In order | Late by k points |
|---|---|---|
| `apply` | O(1) amortised | O(k) |
| `bust`, `correct` | O(k) | O(k) |
| `position_at` | O(log n) | O(log n) |

**The mistake to avoid** is to push the current position on the end each time. It works until the first late fill, and then the list isn't sorted, so the binary search gives nonsense.

**Follow-up: what if anything can change at any time?** Then O(k) becomes O(n). A Fenwick tree over the times gives O(log n) for both, if the times are known or can be put in buckets. Otherwise use a balanced tree that keeps the sum of each subtree. Both are slower when everything is in order, which is why the workload decides.

**Follow-up: P&L at a time in the past.** Keep the cash in each point as well. The mark at that time has to come from the market data.
