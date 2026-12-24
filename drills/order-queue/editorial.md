`remove` is the point of the exercise. Handle each side on its own: either there's a neighbour whose link changes, or the queue's own `head_` or `tail_` changes. Written that way, the first, last, middle and only order need no special cases.

The total is kept up to date as orders change. Adding it up on demand would cost a walk through the queue, and strategies ask for it far more often than it changes. It needs 64 bits, because the sum of many 32-bit quantities can overflow 32.

A `std::list` plus a stored iterator has the same complexity, but allocates a node for each order. Intrusive links put everything in one object, which can come from a pool.

**Say it aloud:** "Most orders are cancelled, often from the middle of the queue, so I need O(1) removal by pointer. That's why it's a doubly linked list and not a deque."
