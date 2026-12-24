## Prerequisites

**What you should already know**

- What bids, asks and the spread are
- What price-time priority means
- `std::map`, `std::unordered_map` and `std::list`, and the cost of their main operations

**What to study first**

- [Order books](https://en.wikipedia.org/wiki/Order_book)
- [Iterator invalidation](https://en.cppreference.com/w/cpp/container#Iterator_invalidation) for each container
- Order-by-order feeds: the exchange sends every add, cancel and reduction, and you rebuild the book
- In Daemon: problem 11, LRU Cache for Reference Data

## Task

Build a limit order book for one instrument, as you would from an exchange's order-by-order feed. The book records resting orders and answers questions about them. It does **not** match orders.

```cpp
enum class Side { buy, sell };

struct Level {
    std::int64_t price;
    std::uint64_t qty;     // total quantity at this price
    std::uint32_t orders;  // number of orders at this price
};

class OrderBook {
public:
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty);
    bool cancel(std::uint64_t id);
    bool reduce(std::uint64_t id, std::uint32_t by);
    bool modify(std::uint64_t id, std::int64_t price, std::uint32_t qty);

    std::optional<Level> best_bid() const;
    std::optional<Level> best_ask() const;
    std::size_t depth(Side side, std::span<Level> out) const;
    std::optional<std::uint64_t> front(Side side) const;
    std::size_t size() const;
};
```

## Requirements

Orders on the same side at the same price form a **level**. A level is a queue: orders join at the back.

| Function | Behaviour |
|---|---|
| `add` | Adds an order to the back of its level. Returns `false` if `qty` is 0 or the id is already in the book |
| `cancel` | Removes the order. Returns `false` if the id isn't in the book |
| `reduce` | Lowers the order's quantity by `by`, and keeps its place in the queue. If `by` is at least the remaining quantity, removes the order. Returns `false` if the id isn't in the book or `by` is 0 |
| `modify` | Gives the order a new price and quantity, on the same side. Returns `false` if the id isn't in the book or `qty` is 0 |
| `best_bid`, `best_ask` | The highest buy level and the lowest sell level, or `std::nullopt` if that side is empty |
| `depth` | Writes the best levels to `out`, best first, until `out` is full or there are no more. Returns how many it wrote, and leaves the rest of `out` alone |
| `front` | The id at the front of the queue at the best price on that side, or `std::nullopt` if the side is empty |
| `size` | The number of orders in the book |

- A call that returns `false` changes nothing.
- `modify` keeps the order's place in the queue only if the price is unchanged and the new quantity is not higher than the current one. Otherwise the order goes to the back of the queue at its new price.
- A level with no orders doesn't exist, and is never reported.
- An id can be used again once its order has left the book.
- The book may be crossed (best bid at or above best ask). Store what you're told.

## Constraints

- A price can be any `int64_t`, including negative values and both extremes. You can't size an array by price.
- Let *L* be the number of levels on a side. Take average time for hash lookups.

| Operation | Required time |
|---|---|
| `cancel`, `reduce` and `modify` | O(log *L*) |
| `add` | O(log *L*) |
| `best_bid`, `best_ask`, `front` | O(1) |
| `depth` | O(levels written) |

- No operation may depend on the number of orders at a price. The performance test uses long queues and compares you with a book that searches them.
- The tests never copy or move a book.

## Example

```cpp
OrderBook book;
book.add(1, Side::buy, 100, 50);
book.add(2, Side::buy, 100, 30);
book.add(3, Side::buy, 99, 10);
book.best_bid();                 // {100, 80, 2}
book.front(Side::buy);           // 1

book.modify(1, 100, 60);         // quantity went up, so 1 moves behind 2
book.front(Side::buy);           // 2

book.reduce(2, 10);              // 2 keeps its place, with 20 left
book.best_bid();                 // {100, 80, 2}

book.cancel(1);
book.cancel(2);
book.best_bid();                 // {99, 10, 1}
```

## Why this matters

The order book is the central data structure of a trading system, and a common design question. Activity is concentrated near the best price, and most orders are cancelled rather than filled. An answer that makes `add` fast but searches the queue on `cancel` has optimised the wrong operation.
