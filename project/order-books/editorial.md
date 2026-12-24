## Approach

Two structures do the work:

- A hash map from id to order, because most messages name only an id.
- For each book, a sorted map from price to total quantity on each side. The bids sort in descending order, so on both sides the best level is the first one.

There's no need to keep the orders of each level in a queue. The strategy only needs totals, and an id already leads to its price and side. An exchange's own matching engine does need the queue.

`Execute`, `Reduce` and `Delete` are the same operation with different quantities, so they share one function. It takes the quantity off the order, then off the level, and drops either one when it reaches 0. Adding is the same change with the opposite sign.

## What changed?

The book stores its `Bbo` and updates it with each change. `on` compares the new one with the old one. That's simpler than working out from the message whether it touched the best level, and it can't disagree with what `bbo` returns.

## Trusting the book

There are two flags for each book. `valid` says whether the strategy may use it. `refreshing` says that a refresh has begun, and nothing has been lost since.

One flag isn't enough. Suppose a refresh takes three packets, and the second is lost:

```
RefreshBegin, AddOrder ...     the book is invalid, and being rebuilt
(lost)                         invalidate()
AddOrder ..., RefreshEnd       is it valid now?
```

If `RefreshEnd` always makes the book valid, the orders in the lost packet are missing from a book that says it's correct. Nothing will put that right until the next refresh. This kind of bug rarely shows up in a short test, and it costs real money.

## Complexity

| Message | Time |
|---|---|
| The four order messages | O(log levels), plus a hash lookup |
| `RefreshBegin` | O(orders in all the books) |
| `invalidate` | O(instruments) |

`RefreshBegin` scans every order to find those of one instrument. Keeping a list of ids for each book would make it proportional to that book, at the cost of more work on every add and remove. Refreshes are rare, so the scan is a fair trade here.

## Trade-offs

`std::map` allocates a node for each level, and nodes are scattered in memory. Faster designs:

- **A sorted `std::vector` of levels with the best at the back.** Most changes are near the best price, so little has to move. This is often the quickest for real books, despite its linear worst case.
- **An array indexed by price.** Finding a level takes constant time. It needs a known price range or a way to recentre, and finding the next best level needs a scan or a bitmap.
- **A flat hash map for the orders**, with memory reserved in advance, since the id lookup is often the largest cost through its cache miss.

## Follow-up questions

- **How would you support the top 5 levels?** Walk the first 5 entries of each map. To report changes, compare those 5 with the last ones you published.
- **How can you check a book in production?** Look for a bid at or above the ask, compare with the feed's own snapshots or checksums, and count messages for unknown ids. A rising count means that you've missed something.
- **What would you do instead of waiting for a refresh?** Request the lost packets, or load a snapshot on another connection and replay the messages that came after it.
- **Why keep applying messages to an invalid book?** Orders added now will still be there later, and a trader's screen may prefer a doubtful price to none. It isn't needed for correctness here, since a refresh starts from nothing.
