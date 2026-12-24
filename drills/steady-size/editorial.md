The best rectangle is limited by some second's depth. For that depth it stretches until the first smaller depth on each side. A monotonic stack finds both sides in one pass:

- The stack holds increasing depths that could still extend to the right.
- When a smaller depth arrives, it ends the ones above it. For each one popped, the new depth is the right edge.
- The left edge is just after the entry now on top, since that's the nearest smaller one.

A final sentinel depth of -1 closes everything left on the stack. Forgetting it is the most common bug, and rising input is what exposes it.

With equal depths, the first ones popped get a left edge that's too short, but the last of the group gets the full width, so the maximum is right.

**Complexity:** O(n) time and space. This is LeetCode 84, Largest Rectangle in Histogram, under another name.
