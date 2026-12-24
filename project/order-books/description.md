## Prerequisites

**What you should already know**

- What bids, asks and price levels are
- `std::map` and `std::unordered_map`, and what each operation costs

**What to study first**

- In Daemon: the lesson [order book design](/learn/order-book-design), then the problem [order book](/problems/order-book) if you haven't built one before

## Where this fits

This is the second of six stages:

```
packets -> feed handler -> ORDER BOOKS -> strategy -> order manager -> exchange
```

Your feed handler from stage 1 now gives you messages once each, in order. This stage turns them into the best prices for each instrument. It also has to know when those prices are wrong, because packets were lost.

You're given `types.hpp` and `exchange.hpp`. The tests also connect these books to your feed handler, or to the reference one if you haven't finished stage 1. Later stages include your code as `order_books.hpp`.

## Task

```cpp
class Books {
public:
    explicit Books(std::size_t instruments);

    bool on(const AddOrder& m);
    bool on(const Execute& m);
    bool on(const Reduce& m);
    bool on(const Delete& m);
    bool on(const RefreshBegin& m);
    bool on(const RefreshEnd& m);

    void invalidate();

    bool valid(Instrument i) const;
    const Bbo& bbo(Instrument i) const;
    std::size_t orders() const;
};
```

There's one book for each instrument, from 0 to `instruments - 1`. At the start, every book is empty and valid.

## Requirements

### Best prices

`bbo(i)` gives the highest bid and the lowest ask, each with the total quantity of all the orders at that price. A side with no orders has a price and quantity of 0. Prices can be 0 or negative, so only the quantity shows that a side is empty.

Total quantities can go past the range of `Qty`, which is why `Bbo` uses 64 bits for them.

`orders()` is the number of orders that remain, in all the books together.

### Orders

| Message | Effect | Ignored if |
|---|---|---|
| `AddOrder` | Adds an order | The instrument doesn't exist, the quantity is 0 or less, or an order with that id is still in any book |
| `Execute`, `Reduce` | Both take `qty` off the order. If that's all it has left or more, the order is removed | The id is unknown, or the quantity is 0 or less |
| `Delete` | Removes the order | The id is unknown |

A message that's ignored changes nothing, and returns `false`. After a gap in the feed, unknown ids are normal.

Ids are unique across all instruments. Once an order has gone, its id can be used again. `Execute`, `Reduce` and `Delete` always name the same instrument as the `AddOrder` did, so you don't have to check it.

### Valid and invalid books

The feed handler reports lost packets, and then `invalidate()` is called. Every book becomes invalid, since any of them could have been in those packets. The orders are kept, and later messages still apply.

From time to time, the exchange sends a book again from nothing: a `RefreshBegin`, an `AddOrder` for each order, then a `RefreshEnd`. They can be spread over several packets, with messages for other instruments in between.

- `RefreshBegin` forgets every order in that book, and makes it invalid. If a refresh of it was already under way, it starts again. Other books don't change.
- `RefreshEnd` makes the book valid, but only if a refresh is under way: there has been a `RefreshBegin` for it, with no `invalidate()` or `RefreshEnd` since. Otherwise it changes nothing. A refresh with a gap in the middle is no use, because the lost packet may have held some of the orders.

Both are ignored if the instrument doesn't exist.

`bbo(i)` of an invalid book is the best of the orders that you do know about.

### What `on` returns

`on` returns `true` when the strategy should look at the instrument again:

- For the four order messages: the book is valid, and its `Bbo` is now different from before the message, in price or quantity.
- For `RefreshBegin`: the book was valid before.
- For `RefreshEnd`: the book has just become valid.

In all other cases it returns `false`. That includes any order message for an invalid book.

## Constraints

- `valid` and `bbo` are only called with an instrument that exists.
- An order message must be handled in at most logarithmic time in the number of orders. A test has 100,000 orders in one book. `RefreshBegin` and `invalidate` can be linear.
- One thread only.

## Example

```cpp
Books books(2);
books.on(AddOrder{0, 1, 501, Side::buy, 10, 99});    // true: bid 99 x 10
books.on(AddOrder{0, 2, 502, Side::buy, 5, 98});     // false: not the best price
books.on(AddOrder{0, 3, 503, Side::sell, 7, 101});   // true: ask 101 x 7
books.on(Execute{0, 4, 501, 4});                     // true: bid 99 x 6
books.on(Delete{0, 5, 501});                         // true: bid 98 x 5

books.invalidate();                                  // valid(0) and valid(1) are false
books.on(RefreshBegin{0, 6});                        // false: it was already invalid
books.on(AddOrder{0, 6, 503, Side::sell, 7, 101});   // false: still invalid
books.on(RefreshEnd{0, 6});                          // true: valid(0) is true again
```

## Why this matters

Every trading strategy starts from a book like this one, and "design an order book" is a classic quant developer question. Most candidates get the prices right. Fewer think about what happens when a packet goes missing, and a strategy that trades on a wrong book loses money quickly, because it looks as if there are bargains everywhere.

The return value matters too. Most messages don't change the best price, and skipping those is the easiest way to make a system faster.
