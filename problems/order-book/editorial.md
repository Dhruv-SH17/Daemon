## Approach

Each order is reachable in two ways:

- **By id**, through a hash map. `cancel`, `reduce` and `modify` start here.
- **By price and time**, through a sorted map of levels. Each level holds a doubly linked list of its orders.

The list is **intrusive**: the links live inside the order itself. Once the hash map finds the order, its neighbours and its level are one pointer away, so nothing is searched.

Each level also stores its total quantity and order count. `best_bid` and `depth` then read one small struct per level.

## One comparison for both sides

Bids sort high to low, asks low to high. Two maps with different comparators have different types, which leads to duplicated code. The solution stores bids under the key `~price` instead. That equals `-price - 1`, so it reverses the order. Unlike `-price`, it can't overflow when the price is `INT64_MIN`.

## Pointer stability

Orders point to each other and to their level, so their addresses must not change. `std::unordered_map` and `std::map` are both node-based. Rehashing moves the buckets, not the elements. An open-addressing hash map or a `std::vector` that grows would break this. With those, store indices into a pool instead of pointers.

## Complexity

| Operation | Time |
|---|---|
| `add` | O(log L) to find the level |
| `cancel`, `reduce` | O(1), plus O(log L) when a level empties |
| `modify` | O(1) in place, otherwise O(log L) |
| `best_bid`, `best_ask`, `front` | O(1): `begin()` on a `std::map` is constant time |

Hash operations are O(1) on average. A rehash makes a single `add` O(n), which matters for tail latency, so call `reserve` at start-up.

## Making it faster

The textbook complexity is good, but every node is a separate allocation, so memory is scattered. In a real system:

- **Pool the orders.** Allocate them in one array and reuse freed slots through a free list. This removes `malloc` from the hot path and allows 32-bit indices in place of 64-bit pointers.
- **Use an array for levels.** If prices fall within a known band, index by tick offset from a base price. Finding a level is then O(1), and levels near the best price share cache lines. You need a plan for prices outside the band.
- **Use a sorted vector for levels.** Put the best price at the back. Inserts near the back move few elements, and most activity is there.
- **Use a flat hash map** for ids, or a plain array if the exchange numbers orders densely.

## Follow-up questions

- **Why does an increase lose priority, but a decrease doesn't?** An increase asks for more than the order queued for, which would be unfair to those behind it. A decrease only helps them. Many exchanges follow this rule, but check each one's specification.
- **How would you report an order's position in its queue?** Walking the list is O(n). A Fenwick tree over arrival slots gives O(log n). Many strategies only estimate it.
- **How would another thread read the best price?** Keep one writer, and publish a copy of the top of the book through a seqlock (a version counter that tells readers to retry if a write overlapped).
- **How do you check a book in production?** Watch for a crossed book outside auctions, compare against periodic snapshots, and rebuild after a sequence gap.
