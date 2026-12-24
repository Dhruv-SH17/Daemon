## Prerequisites

- What bids, offers, positions and fills are: [Markets and orders](/learn/markets-and-orders)
- Why a market maker has limits: [Market making and risk](/learn/market-making-and-risk)
- A rate limit over a sliding window

## Task

This is stage 4 of 6. The strategy from stage 3 says what it wants to have in the market: a price and a quantity on each side of each instrument. That's only a wish. This stage turns it into real orders, keeps track of them while messages cross on the wire, and refuses anything that breaks a risk limit.

```
feed handler -> order books -> strategy -> ORDER MANAGER -> exchange
                                  ^              |  ^           |
                                  +--- fills ----+  +- replies -+
```

`types.hpp` is given. It has `Quote`, `NewOrder`, `CancelOrder`, the exchange's replies and `Fill`. You don't need code from the earlier stages.

Implement `OrderManager`. `Limits` is part of the starter code, so keep it as it is.

```cpp
template <class Gateway>
class OrderManager {
public:
    OrderManager(Gateway& gateway, std::size_t instruments, Limits limits);

    void set_target(Instrument i, Side side, Quote target, std::uint64_t now);

    std::optional<Fill> on(const Filled& m, std::uint64_t now);
    void on(const Rejected& m, std::uint64_t now);
    void on(const Cancelled& m, std::uint64_t now);

    void halt();
    bool halted() const;
    std::int64_t position(Instrument i) const;  // bought minus sold, in lots
    std::uint64_t blocked() const;
};
```

You send with `gateway.send(NewOrder{...})` and `gateway.send(CancelOrder{...})`. The gateway never calls you back from inside `send`: replies arrive later, through `on`. There's no message for "accepted".

## Requirements

A **slot** is one side of one instrument. Each slot has at most one order and one target.

An order is **live** from when you send it until you're told that it has gone: by `Rejected`, by `Cancelled`, or by fills that add up to its whole quantity. Sending a cancel doesn't end it. Its **open** quantity is what hasn't been filled yet.

**Following the target**

- `set_target` replaces the slot's target. A target with a quantity of 0 means "no order".
- With no live order and a target above 0, send a new order with exactly the target's price and quantity, if the limits allow it.
- With a live order, keep it if its price equals the target's price and its open quantity is no more than the target's quantity. So an order that has been partly filled keeps its place, and isn't topped up. Otherwise, send a cancel.
- Cancel each order at most once. While you wait for the reply, `set_target` only records the newest target.
- Never send a replacement while the old order is live. When `Cancelled` arrives, act on the current target straight away.

**Replies**

- `Filled`: change the position, and return a `Fill` with the instrument and side of your order, and the price and quantity from the message. This includes fills that arrive after you've sent a cancel, or after a halt.
- When an order is filled completely, clear the slot's target too, even if it was changed since. The caller will set a new one, now that the position is different.
- `Rejected`: the order has gone. Clear the target, because the same order would only be rejected again.
- `Cancelled`: the order has gone, but the target stays. It can also arrive when you didn't ask for it, and is treated in the same way.
- Ignore `Rejected` and `Cancelled` for an id that isn't live. A cancel that arrives after the order has filled gets no reply.
- A `Filled` for an id that isn't live, or with a quantity that's 0, negative or more than is open, means your view of the world is wrong. Call `halt`, change nothing else, and return `std::nullopt`.

**Limits**, checked for each new order. A cancel is never blocked.

| Limit | The order is allowed only if |
|---|---|
| `max_order` | its quantity is no more than this |
| `max_notional` | the size of its price, ignoring the sign, times its quantity is no more than this. Any 64-bit price must be handled without overflow |
| `max_position` | the position wouldn't go past this, long for a buy or short for a sell, if the order filled completely. Ignore the order on the other side |
| `max_per_second` | fewer than this many new orders were sent less than 1,000,000,000 ns before `now`. An order sent exactly one second ago doesn't count, and nor do blocked orders. If the limit is 0, nothing can be sent |

- Each time a limit, or a halt, stops an order that would otherwise have been sent, add 1 to `blocked`. Keep the target, but don't retry by yourself: the next `set_target` for the slot tries again.

**Halting**

- `halt` sends a cancel for every live order that doesn't have one yet, and no new order is ever sent again. Halting twice does nothing more.

**Ids**

- Every order needs an id that isn't 0 and has never been used by this manager. Apart from that, you can choose them.

## Constraints

- Instruments are always in range, limits are never negative, and `now` is in nanoseconds and never goes backwards. It can start at 0.
- Everything runs on one thread.
- Handle a reply without searching through the orders. The tests can't check this, but an interviewer will.

## Example

```cpp
OrderManager<Gateway> m(gateway, 1, Limits{});
m.set_target(0, Side::buy, {100, 10}, 0);  // sends: buy 10 at 100
m.set_target(0, Side::buy, {101, 10}, 1);  // sends: cancel
m.set_target(0, Side::buy, {102, 10}, 2);  // sends nothing: still waiting
m.on(Filled{id, 100, 4}, 3);               // returns a Fill. The position is 4
m.on(Cancelled{id}, 4);                    // sends: buy 10 at 102
```

## Why this matters

Between sending a cancel and hearing back, you don't know whether the order still exists. A system that assumes it has gone can end up with twice the position it meant to have. "Your cancel crossed with a fill: what happens?" is a good interview question, because the answer shows whether someone has thought about real order flow.

Risk checks are the last line of defence against every bug upstream. In 2012, Knight Capital lost over $400 million in about 45 minutes, when faulty code sent orders that nothing stopped. Checks before a trade are now required of brokers with market access in the US, so every firm has a component like this one, and it has to be both fast and right.
