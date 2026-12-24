Put everything in a hash set, then count upwards, but only from IDs that start a run. An ID starts a run if its predecessor is missing.

There's a loop inside a loop, but it's still O(n). Each ID is checked once as a possible start, and visited once more by the run that contains it. Without the start check, one long run costs O(n^2).

The ends of the range need care. Unsigned arithmetic wraps, so `0 - 1` is the largest value, and `max + 1` is 0.

**Say it aloud:** "The inner loop only runs from the start of a run, so the total work across all runs is n, not n per ID."
