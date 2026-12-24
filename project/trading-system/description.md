## Prerequisites

- Stages 1 to 4 of this project. This stage is compiled with your accepted code for each, or with the reference code if you haven't finished one
- How the parts of a trading system fit together: [Trading system design](/learn/trading-system-design)
- What gaps in a feed are, and how they're repaired: [Market data pipelines](/learn/market-data-pipelines)
- `std::variant` and `std::get_if`

## Task

This is stage 5 of 6. You have four parts that work alone. Connect them, so that packets go in at one end and orders come out at the other.

```
packets -> FeedHandler -> Books -> Strategy -> OrderManager -> gateway
                                      ^            ^              |
                                      +-- fills ---+-- replies ---+
```

These files are beside your code: `types.hpp`, `feed_handler.hpp`, `order_books.hpp`, `strategy.hpp` and `order_manager.hpp`. The tests also use `exchange.hpp`, a small simulated exchange that sends you market data and fills your orders.

```cpp
template <class Gateway>
class TradingSystem {
public:
    static constexpr std::uint64_t kGapTimeout = 1'000'000;  // nanoseconds

    TradingSystem(Gateway& gateway, std::size_t instruments, QuoteParams params, Limits limits);

    void on_packet(std::span<const std::byte> packet, std::uint64_t now);
    void on_timer(std::uint64_t now);
    void on_order_event(const OrderEvent& event, std::uint64_t now);
    void halt();  // halts the order manager

    const Books& books() const;
    const Strategy& strategy() const;
    const OrderManager<Gateway>& orders() const;
    const FeedStats& feed_stats() const;
};
```

## Requirements

**When to quote**

An instrument is **due** for new quotes when:

- `Books::on` returned `true` for one of its messages, or
- the feed handler called `on_gap`, which makes every instrument due, or
- one of your orders in it was filled.

To quote an instrument, call `Strategy::quote` once with its current best prices and whether its book is valid. Then call `set_target` for the buy side, and then for the sell side.

- Quote every due instrument once at the end of each `on_packet`, `on_timer` and `on_order_event`, after everything else that the call does. Then it's no longer due.
- So never quote in the middle of a packet. The messages in one packet can be parts of a single change, and the book between them may never have existed.
- Don't quote an instrument that isn't due. That would retry rejected and blocked orders for no reason.
- Several instruments can be quoted in any order.

**Gaps**

- The feed handler holds later packets while one is missing. Call its `give_up` when it has been waiting for the same sequence number for `kGapTimeout` or longer.
- The clock starts at the `now` of the call in which the feed handler began to wait for that number. Later packets don't restart it unless the number changes.
- Check the clock in `on_timer`, and in `on_packet` after the feed handler has been given the packet. So a missing packet that arrives late, but before you've given up, is still used.
- Give up on one gap at most in each call. If the feed handler is then waiting for another number, its clock starts at this call's `now`.
- After a gap, books can't be trusted until they're refreshed. Tell `Books` with `invalidate`. Quoting with `valid` set to `false` then makes the strategy withdraw its quotes.
- After a long outage, a packet can be too far ahead to hold. The feed handler then gives up by itself and calls `on_gap` while you're giving it the packet. There's no timeout in that case: the quotes are withdrawn by the end of that `on_packet`.

**Order events**

- Pass each event to the order manager.
- If it returns a `Fill`, pass that to `Strategy::on_fill`, and the instrument is due. If a `Filled` event returns nothing, the strategy must not hear about it.

## Constraints

- `now` is in nanoseconds, never goes backwards, and can start at 0.
- Everything runs on one thread. The gateway never calls you back from inside `send`.
- Packets can be lost, repeated, out of order or damaged, and can mention instruments that you don't have. The earlier stages already handle all of that.
- The system can't be copied or moved. Its parts may hold references to each other.

## Example

With the default parameters, and one instrument:

```cpp
TradingSystem<Gateway> s(gateway, 1, {}, {});
s.on_packet(p1, 0);  // p1 adds a bid of 10 at 100 and an offer of 10 at 104
// The fair price is 102, so this sends: buy 10 at 100, sell 10 at 104
s.on_order_event(Filled{buy_id, 100, 10}, 1);
// The position is 10, and the bid is due again. This sends: buy 10 at 100
```

## Why this matters

Many system design interviews for these roles come down to this diagram. The parts are well known, so the questions are about the joints. When exactly do you act on a packet? What do you do with your live orders when data goes missing? Which events should trigger new quotes, and which shouldn't?

The tests trade against a random market with lost, repeated and late packets, then compare your position and cash with the exchange's. Real firms do the same comparison, and call it reconciliation. A difference of one lot is a serious problem, because it means that something you believe about the market is false.
