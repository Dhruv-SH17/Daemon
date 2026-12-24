## Approach

Keep the rules in small functions, and let `submit` read like the specification: validate, accept, match, deal with the remainder.

- `crosses` decides whether a price is acceptable. It is the only place that knows about sides and market orders.
- `can_fill` is the check for fill or kill. It only reads the book.
- `match` is one loop for all four types.
- The remainder rests for a limit order, and is cancelled for the others.

A FOK order that passes `can_fill` always fills completely in `match`, because both walk the same levels with the same `crosses`. If it fails, `left` is still the full quantity and the shared code cancels it.

## Data structures

| Structure | Used for |
|---|---|
| `std::map` of levels for each side, best price first | Finding the best price |
| `std::list` of orders in each level | Time priority, and removal from the middle |
| `std::unordered_map` from id to position | Cancel, and spotting duplicate ids |

The position holds two iterators. Iterators into `std::map` and `std::list` stay valid until their own element is erased, so other orders can come and go.

Bids are stored under the key `~price`, so both maps sort best first and share one type. Unlike negation, `~` can't overflow at `INT64_MIN`.

## Details that catch people out

- **Trade price.** Trades happen at the resting order's price, so the incoming order gets the better deal when the prices differ.
- **FOK after partial matching.** If you match first and discover a shortfall later, you'd have to undo trades that have already been reported. Check first.
- **FOK and the limit.** Count only the levels the order can trade with, not the whole side.
- **Sums in 32 bits.** Two resting orders can together exceed `uint32_t`, so the FOK sum must be 64-bit.
- **The index.** A fully filled resting order must leave the index as well as the book. Otherwise a later cancel follows a dangling iterator.

## Complexity

| Operation | Time |
|---|---|
| Add a resting order | O(log L) |
| Match | O(1) for each trade, and amortised O(1) for each level emptied |
| FOK check | O(levels examined) |
| Cancel | O(1), since the position holds iterators |

These take hash operations as O(1) on average. Erasing from a `std::map` by iterator is amortised constant time.

## Follow-up questions

- **How would you make it faster?** Take orders from a pool, use intrusive lists, and replace the map with an array indexed by tick if the price range is known. See the order book problem.
- **How do you use more than one core?** Usually by giving each instrument to one thread. Matching within one instrument is sequential by nature, because each result depends on the one before.
- **How would you add an amend?** A smaller quantity at the same price can be changed in place. Anything else is a cancel followed by a new order, and loses priority.
- **How would you prevent self-trades?** Give each order an owner. When the owners match, cancel the incoming order, the resting order or both, depending on the exchange's rules. Fill or kill then has to skip quantity from the same owner.
- **How would you add iceberg orders?** Show a small quantity and hold the rest in reserve. When the visible part fills, refresh it from the reserve and move the order to the back of the queue.
- **How would you test it?** Compare with a slow, obvious model on random input, and check invariants: the book is never crossed after a call, and quantity in equals quantity traded, cancelled and resting.
