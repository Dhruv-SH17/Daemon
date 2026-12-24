With the alerts sorted by price, the ones that a trade sets off are always at one end. Two `multimap`s do it: a trade takes everything up to `price` from the start of `above_`, and everything from `price` onwards from the end of `below_`.

| Operation | Before | Now |
|---|---|---|
| `add` | O(n) | O(log n) |
| `cancel` | O(n) | O(1) on average, through the stored iterator |
| `on_price`, nothing fires | O(n) | O(log n) |
| `on_price`, k fire | O(n) | O(log n + k log k) |

`on_price` could compare with the first element instead of searching, which makes the quiet case O(1). That's worth saying, and the next interviewer question may depend on it.

**The trap** is the order. Walking the map gives ids by price, and alerts at one price in the order they were added, which looks right in a quick test. A sequence number and a sort restore the order of arrival.

**Why not a heap?** It finds the next alert just as fast and is kinder to the cache. But cancelling means marking the entry as dead and skipping it later, and a client that adds and cancels all day fills the heap with dead entries unless you also clean it up.

**Memory:** each alert is now two allocations, one tree node and one hash node. If that showed up in a profile, a flat sorted structure or a node pool would be the next step.
