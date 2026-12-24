## Approach

A loop is profitable if its rates multiply to more than 1. Take logarithms: the logs must add up to more than 0. Negate them, and the question becomes "is there a loop with a negative total?". That is what the Bellman-Ford algorithm detects.

1. Give each quote the weight `-log(rate)`.
2. Relax every edge, n times over. Relaxing means: if going through this edge is shorter, record the new distance and the parent.
3. A shortest path without a loop has at most n - 1 edges. If something still improves in round n, there's a negative loop.
4. Walk back along the parents to find it.

Dijkstra's algorithm won't do, because it assumes that no weight is negative.

## Details that catch people out

- **Where to start.** A loop may be unreachable from currency 0. Starting every distance at 0 acts as an extra node with a free edge to every currency.
- **The currency you detect may not be in the loop.** It could be downstream of it. Going back n parents always lands on the loop, since a chain that long must repeat.
- **Rounding.** `log(2) + log(0.5)` is exactly 0 here, but most consistent rates give something like 10^-16. Without a tolerance, you report profits that don't exist. The tolerance must also be small enough that a real profit, spread over up to n trades, still shows: here 400 x 10^-9 is far below log(1.0001).
- **Direction.** Parents run backwards, so reverse the loop. `{2, 1, 0}` isn't the same set of trades as `{0, 1, 2}`.

## Complexity

O(n x quotes) time in the worst case and O(n + quotes) space. The early exit matters: with no profitable loop, it usually settles in a few rounds.

Floyd-Warshall also works, in O(n^3), and is shorter to write. It's a good choice when nearly every pair is quoted, but recovering the loop takes more care.

## Follow-up questions

- How do you find the **most** profitable loop? Finding the simple loop with the largest product is NP-hard in general. In practice you limit the length to 3 or 4 trades and check them all.
- How do you include fees? Multiply each rate by (1 - fee) before taking the log.
- Rates change thousands of times a second. Do you rerun it all? No. A new profitable loop must use the changed quote, so search only for the best path from its `to` back to its `from`. For triangles, that's one pass over the currencies.
- What stops you making this profit? Quoted sizes, latency, and the risk that only some of the trades fill.
