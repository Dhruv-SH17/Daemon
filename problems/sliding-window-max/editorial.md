## Approach

Take the high first. If a new trade is at a price greater than or equal to an older one, the older trade can never be the high again: it is no better, and it expires no later. So throw it away.

What remains is a queue whose prices strictly decrease from oldest to newest, called a monotonic queue:

- **Add:** pop from the back while the back is no better than the new price, then push.
- **Expire:** pop from the front while the front is too old.
- **High:** read the front.

A second queue with the comparison reversed gives the low.

## Why it is amortised O(1)

Each trade is pushed once and popped at most once per queue. A single `add` may pop many entries, but n calls do at most 2n pushes and 2n pops. The worst case for one call is still O(n), which matters if you care about tail latency.

## Details that catch people out

- **Expiry without a trade.** If the feed goes quiet, nothing calls `add`, so the high would go stale. That is why `advance` exists.
- **More than one expiry per call.** With a fixed count, at most one entry leaves per step. With timestamps, a single step can expire everything, so you need `while`, not `if`.
- **Overflow.** `ts + window <= now` can overflow. `now - ts >= window` can't, because both times are non-negative.
- **Equal prices.** When popping, treat equal prices as beaten. The newer trade lasts longer. Keeping both is also correct, but uses more memory.

## Alternatives

| Method | Add | Query | Notes |
|---|---|---|---|
| Rescan the window | O(1) | O(n) | Fine for tiny windows |
| `std::multiset` | O(log n) | O(1) | Allocates per trade |
| Heap with lazy deletion | O(log n) | amortised | Stale entries build up |
| Monotonic queue | amortised O(1) | O(1) | Best for minimum and maximum |

## Follow-up questions

- How do you avoid allocation? Replace `std::deque` with a ring buffer. You need a bound on the number of trades in a window, or a policy for when it fills up.
- How do you bound the worst case per call? Divide the window into, say, 64 time buckets that each hold a high and a low. Expiry becomes approximate, but memory and the work per call are fixed.
- Does the same idea work for a rolling sum or VWAP? There you don't need a monotonic queue, because a sum can be undone: add the new trade and subtract the expired one. You do have to keep every trade in the window.
- What about a rolling median? Use two heaps with lazy deletion, or an ordered structure that tracks sizes. It costs O(log n).
