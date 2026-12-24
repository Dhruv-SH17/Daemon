## Approach

The earliest start of a stage is the latest end among its dependencies:

`start[j] = max over i before j of (start[i] + duration[i])`

That's a dynamic programme over a graph. It needs the stages in an order where all of a stage's dependencies come first, which is a topological order. Kahn's algorithm produces that order one stage at a time, so both steps fit in one loop.

When a stage leaves the queue, everything before it has finished, so its start is final. Pass its end time on to each stage that waits for it, and note who set the start (`held_by`). Walking back along `held_by` from the stage that ends last gives the critical path.

## Details that catch people out

- **Cycles.** If fewer than n stages were processed, the rest are in a cycle or behind one. Check this before using the results.
- **When a zero-length stage holds up another.** `end > start[j]` is false when both are 0, so the dependency wouldn't be recorded. That's harmless here, because the chain can also begin at any stage that starts at 0. Recording the first one anyway keeps the chain complete.
- **Longest path.** Finding the longest path in a general graph is NP-hard. It's easy here only because there are no cycles.

## Complexity

O(stages + dependencies) time and space. Recursion with memoisation has the same complexity, but a chain of 200,000 stages risks overflowing the stack. Without memoisation, it follows every route, and diamonds make those exponential.

## Follow-up questions

- Which stages could be late without delaying the finish? Do the same calculation backwards to get each stage's latest start. The difference is its slack, and critical stages have none.
- What if only k stages can run at once? Then it's a scheduling problem that's NP-hard in general. The usual heuristic starts whichever ready stage has the longest chain still to come.
- How much could unlimited cores help? Total work divided by the critical path length is the best possible speed-up.
