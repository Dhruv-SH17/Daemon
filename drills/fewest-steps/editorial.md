All steps cost the same, so a breadth-first search (BFS) reaches each square by a shortest route the first time. The queue always holds squares at distance d, followed by some at d + 1.

Using the distance array as the visited marker saves a second array. Set it when a square **enters** the queue. If you wait until it leaves, several neighbours will have queued it already, and without another check, each copy queues more.

A depth-first search finds *a* route, not the shortest.

**Complexity:** O(rows x columns) time and space.
