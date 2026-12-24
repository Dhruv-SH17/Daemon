Sort by start. After that, a report can only overlap the **last** merged interval, because every earlier one ended before that one began.

The usual bug is `out.back().end = r.end`. When one outage lies inside another, that shortens the result. Take the maximum.

Always ask whether the intervals are half-open, and whether touching counts as overlapping. It decides between `<` and `<=`.

**Complexity:** O(n log n) for the sort, then O(n).
