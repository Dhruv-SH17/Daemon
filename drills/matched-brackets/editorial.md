The most recent opener must close first. "Most recent first" is what a stack gives you.

Pushing the **closer you expect**, rather than the opener, turns the match into one comparison and avoids a second lookup table.

Three failures are easy to forget one of: a closer with an empty stack, a closer of the wrong kind, and a stack that isn't empty at the end.

**Complexity:** O(n) time and O(depth) space.
