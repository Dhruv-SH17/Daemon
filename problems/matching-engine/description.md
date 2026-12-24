## Prerequisites

**What you should already know**

- How a limit order book is organised, and how to cancel an order quickly
- The difference between a limit order and a market order

**What to study first**

- [Order matching](https://en.wikipedia.org/wiki/Order_matching_system), especially price-time priority
- [Immediate or cancel](https://en.wikipedia.org/wiki/Immediate_or_cancel) and [fill or kill](https://en.wikipedia.org/wiki/Fill_or_kill) orders
- Deterministic replay: why the same input must always give the same output
- In Daemon: problem 29, Limit Order Book

## Task

Write the matching engine for one instrument. It receives orders and cancels, matches buyers with sellers by price and then time, and reports everything that happens as a sequence of events. The same input must always give exactly the same events.

```cpp
enum class Side { buy, sell };
enum class OrderType { limit, market, ioc, fok };

struct NewOrder {
    std::uint64_t id;
    Side side;
    OrderType type;
    std::int64_t price;  // ignored for market orders
    std::uint32_t qty;
};

enum class EventType { accepted, rejected, trade, rested, cancelled };

struct Event {
    EventType type;
    std::uint64_t id;
    std::uint64_t resting_id = 0;
    std::int64_t price = 0;
    std::uint32_t qty = 0;
};

class MatchingEngine {
public:
    void submit(const NewOrder& order, std::vector<Event>& out);
    void cancel(std::uint64_t id, std::vector<Event>& out);

    std::optional<std::int64_t> best(Side side) const;
    std::uint64_t qty_at(Side side, std::int64_t price) const;
};
```

Both functions append their events to `out`, and leave what's already there alone.

## Submitting an order

**1. Validate.** If `qty` is 0, or an order with the same `id` is resting in the book, emit `rejected` and stop. An id can be used again once its order has left the book.

**2. Accept.** Emit `accepted`.

**3. Match.** The incoming order trades with resting orders on the opposite side.

- A buy at limit price *P* can trade with sells priced at *P* or lower. A sell at *P* can trade with buys priced at *P* or higher. A market order can trade at any price.
- The best price goes first: the lowest sell, or the highest buy.
- At the same price, the order that has rested longest goes first. A partial fill doesn't change a resting order's place.
- Each trade is for the smaller of the two remaining quantities, at the **resting order's price**. Emit one `trade` for each resting order.
- A resting order that is completely filled leaves the book. There is no separate event for this.
- Matching stops when the incoming order is filled, or when no resting order has an acceptable price.

**4. Deal with the remainder.** If the incoming order is completely filled, emit nothing more. Otherwise it depends on the type:

| Type | What happens to the quantity left over |
|---|---|
| `limit` | It rests in the book, behind the other orders at its price. Emit `rested` |
| `market` | It is discarded. Emit `cancelled` |
| `ioc` (immediate or cancel) | It is discarded. Emit `cancelled` |
| `fok` (fill or kill) | Never happens. See below |

**Fill or kill.** Between steps 2 and 3, work out whether the whole quantity can trade at once at acceptable prices. If not, emit `cancelled` for the full quantity and stop. There are no trades, and the book doesn't change.

## Cancelling an order

If the order is resting, remove it and emit `cancelled` with its remaining quantity. Otherwise emit `rejected`.

## Event fields

Fields not listed here are 0.

| Event | `id` | `resting_id` | `price` | `qty` |
|---|---|---|---|---|
| `accepted` | The order | | | Its full quantity |
| `rejected` | The order | | | |
| `trade` | Incoming order | Resting order | Resting order's price | Quantity traded |
| `rested` | The order | | Its limit price | Quantity now resting |
| `cancelled` | The order | | | Quantity cancelled |

## Queries

- `best(side)` is the highest resting buy price or the lowest resting sell price. It is `std::nullopt` if the side is empty.
- `qty_at(side, price)` is the total quantity resting at that price, or 0 if there is none.

## Constraints

- Prices can be any `int64_t`, including negative values.
- The total quantity at one price can be more than 32 bits.
- The engine doesn't know who owns an order, so there is no self-trade check.
- Let *L* be the number of price levels on a side. Take average time for hash lookups. `cancel` takes O(log *L*) time, however many orders are at that price. `submit` takes O(log *L*), plus O(log *L*) for each trade or for each level a FOK order examines. The performance tests use long queues, and compare you with code that searches them.
- The tests never copy or move an engine.

## Example

```cpp
engine.submit({1, Side::sell, OrderType::limit, 101, 10}, out);  // accepted 1, rested 1: 10 at 101
engine.submit({2, Side::sell, OrderType::limit, 100, 5}, out);   // accepted 2, rested 2: 5 at 100
engine.submit({3, Side::buy, OrderType::limit, 101, 12}, out);
// accepted 3
// trade: 3 with 2, 5 at 100      the best price first, at the resting price
// trade: 3 with 1, 7 at 101      order 1 has 3 left

engine.submit({4, Side::buy, OrderType::fok, 101, 4}, out);
// accepted 4, cancelled 4: 4     only 3 are available

engine.submit({5, Side::buy, OrderType::ioc, 101, 4}, out);
// accepted 5, trade: 5 with 1, 3 at 101, cancelled 5: 1
```

## Why this matters

This is a popular design exercise for exchange, bank and trading firm roles, because it tests whether you can turn precise rules into clean code. Determinism matters in practice too. Many exchanges keep a backup engine that replays the same input, and it's only useful if it reaches exactly the same state.
