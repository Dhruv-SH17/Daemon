Dijkstra's algorithm always continues from the nearest unfinished venue. Because no latency is negative, no later route can improve on it, so its distance is final.

C++ priority queues can't update an entry. The standard answer is **lazy deletion**: push a new entry when you find a better route, and when an entry comes out, skip it if it no longer matches `dist`. Leave out that check and the answer is still right, but a busy venue's links are scanned once per stale entry. The heap can then hold one entry per link, and since log(links) is at most 2 log(n), the complexity is unchanged.

**Complexity:** O((n + links) log n).

**Which algorithm?** Equal costs: BFS. No negative costs: Dijkstra. Negative costs: Bellman-Ford, O(n x links). All pairs with n up to about 400: Floyd-Warshall, O(n^3).

**Say it aloud:** "When a venue comes off the heap with its current distance, that distance is final, because every other route is already at least as long."
