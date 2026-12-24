An exchange matches buyers with sellers using an **order book**: a list of everyone who is waiting to trade, and at what price. Anyone who trades keeps a copy of it, updated by the exchange's feed. "Design a limit order book" is probably the best-known design question in this field, because it has a clear answer that you can build up step by step.

If terms such as bid and ask are new, read [Markets and orders](/learn/markets-and-orders) first.

## What's in the book

A **limit order** says: buy (or sell) this many, at this price or better. If it can't trade at once, it waits in the book. That's called **resting**.

```text
        BIDS (buyers)                ASKS (sellers)
   price   orders, oldest first    price   orders, oldest first
   100     [id 7: 50] [id 9: 30]   101     [id 4: 20]
    99     [id 2: 10]              102     [id 8: 75] [id 11: 5]
```

- The **best bid** is the highest buying price: 100. The **best ask** is the lowest selling price: 101.
- All the orders at one price form a **level**.
- Most exchanges use **price-time priority**. A better price goes first. At the same price, the order that arrived first goes first. So each level is a queue.

## Three kinds of feed

| Name | What you receive | What you can know |
|---|---|---|
| L1 | Best bid and ask, with quantities | The top only |
| L2 | The total quantity at each price | Depth, but not who's where in the queue |
| L3 | Every order: add, cancel, execute | Everything, including your place in the queue |

With L2, a book is just a sorted set of (price, quantity). The rest of this lesson is about L3, which needs more.

## Work from the operations

| Operation | How often | What it needs |
|---|---|---|
| Add an order | Very often | Find the level by price, then join the back of the queue |
| Cancel by id | Very often. On many exchanges, most orders end this way | Find the order by id, then leave the queue, often from the middle |
| Execute | Less often | Reduce or remove the order at the front of the best level |
| Read the best price | All the time | It should already be known |

Cancels are the key. The message carries only an id, so you need a way from the id to the order. The order may be anywhere in its queue, so removal from the middle must be fast.

## The standard design

Three structures work together:

```text
hash map:   id 9 ------------------+
                                   v
levels:     price 100 -> [id 7] <-> [id 9]        doubly linked list
            price 99  -> [id 2]
best:       bid 100, ask 101                      kept up to date
```

1. **A hash map from id to order.** It finds any order in O(1).
2. **A doubly linked list for each level.** With `prev` and `next` inside the order, any order can leave in O(1).
3. **An ordered collection of levels**, so that when one empties you can find the next best.

Each level also stores its total quantity, so that nobody has to walk the queue to ask for it.

A cancel is then: look up the id, unlink the order, subtract its quantity from the level, remove the level if it's now empty, and erase the id. No step depends on how many orders there are.

## Storing the levels

This is the choice that interviewers push on.

| Structure | Find a price | Next best level | Good when |
|---|---|---|---|
| `std::map` | O(log L) | O(1), as it's a neighbour | You want correct code quickly, or prices can be anything |
| Sorted vector, best at the back | O(log L) search, then a shift | Next element | There are up to a few hundred levels, active near the best price |
| Array with one entry per tick | O(1) | Scan, or use a bitmap | The price range is known and narrow |

A **tick** is the smallest price step. If prices run from 9,000 to 11,000 ticks, an array of 2,001 levels covers them, and the index is just `price - 9000`:

```cpp
struct TickLevel { std::uint64_t qty = 0; std::uint32_t orders = 0; };

struct TickSide {
    std::int64_t min_price;
    std::vector<TickLevel> levels;
    TickLevel& at(std::int64_t price) { return levels[static_cast<std::size_t>(price - min_price)]; }
};
```

When the best level empties, you must find the next one that isn't. Usually it's one or two ticks away, so a scan is quick. For long gaps, keep one bit per level and search 64 at a time, as in [Bit Toolkit](/problems/bit-toolkit).

Never use floating point for a price. Store whole ticks in an integer, so that equal prices compare equal.

## Changing an order

When you change an order, does it keep its place in the queue? The usual rule is: if the price stays the same and the quantity goes **down**, yes. If the price changes or the quantity goes **up**, it goes to the back. Otherwise, people would queue with a tiny order and enlarge it when they got to the front. Rules differ between exchanges, so check the specification.

## What makes a real one fast

- Take the orders from a [pool](/problems/object-pool), allocated at start-up.
- Use a flat hash map, or an array if the exchange's ids are dense.
- Keep one book per instrument on one thread. Then there are no locks.
- Prices and quantities near the top should share a few cache lines.

A good implementation handles a message in tens to a few hundred nanoseconds, and most of that is cache misses.

## Common mistakes

- **Leaving an empty level behind.** `best` then reports a price where nobody is waiting.
- **Forgetting one of the copies.** Each removal touches the id map, the queue, the level's total and the best price.
- **Sorting both sides the same way.** The best bid is the highest, and the best ask is the lowest.
- **A 32-bit total.** The sum of many 32-bit quantities can overflow it.
- **Assuming that the book can't be crossed.** While you're applying a burst of messages, the best bid can briefly be at or above the best ask.

## In an interview

Ask: one instrument or many? L2 or L3? Is the price range bounded? Which operations are most frequent? Then draw the three structures, and walk through add, cancel and execute.

A sentence worth having: "Cancels dominate, and they arrive by id, so I need id to order in O(1), and O(1) removal from the middle of a queue. That gives me a hash map and an intrusive doubly linked list." Start with `std::map` for the levels, say why, then offer the array by tick as the faster version.
