Only starts and ends change the count, so split each session into two events and sweep through them in time order. This is called a **sweep line**.

The tie matters. Sessions are half-open, so one that ends at 5 isn't open at 5. The end must be handled before a start at the same time. Using -1 and +1 as the second part of a pair makes the default sort do that. If the intervals were closed, you'd need the opposite.

**Alternative:** sort by start, and keep a min-heap of end times. For each session, pop the ends at or before its start, then push its own end. The largest heap size is the peak. That version also tells you **which** room or connection to reuse.

**Complexity:** O(n log n) either way.
