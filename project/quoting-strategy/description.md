## Prerequisites

**What you should already know**

- What the bid, the ask and the spread are
- How converting a `double` to an integer rounds, including for negative numbers

**What to study first**

- In Daemon: the lesson [market making and risk](/learn/market-making-and-risk), and the drills [imbalance and microprice](/drills/imbalance-and-microprice) and [skewed quotes](/drills/skewed-quotes)

## Where this fits

This is the third of six stages:

```
packets -> feed handler -> order books -> STRATEGY -> order manager -> exchange
```

The strategy is a simple market maker. It offers to buy a little below what it thinks the instrument is worth, and to sell a little above, and hopes to earn the difference. It gets the best prices from your books, and says which quotes it wants. It doesn't send orders. Stage 4 does that.

You're given `types.hpp`, which defines `Bbo`, `Quote` and `Quotes`, and `exchange.hpp`. The tests also use your feed handler and order books, or the reference ones for any stage you haven't finished. Later stages include your code as `strategy.hpp`.

## Task

```cpp
struct QuoteParams {
    double half_spread = 1.5;
    double skew_per_lot = 0.02;
    Qty size = 10;
    std::int64_t max_position = 50;
    Price tolerance = 1;
};

class Strategy {
public:
    Strategy(std::size_t instruments, QuoteParams params);

    Quotes quote(Instrument i, const Bbo& best, bool valid);
    void on_fill(Instrument i, Side side, Price price, Qty qty);

    std::int64_t position(Instrument i) const;
    double pnl(Instrument i, double mark) const;
};
```

Instruments are numbered from 0 to `instruments - 1`, and are independent of each other. They share the same parameters.

## Requirements

### `quote`

Returns the quotes that you want in the market now. Follow these steps in order.

**1. Decide whether to quote.** If `valid` is false, either side of `best` has a quantity of 0, or `best.bid >= best.ask`, return `Quotes{}`: no quotes.

**2. Find the fair price.** Weight each best price by the quantity on the *other* side, in `double`:

```
fair = (bid * ask_qty + ask * bid_qty) / (bid_qty + ask_qty)
```

With far more to buy than to sell, the price is likely to rise, so this moves towards the ask. It's often called the microprice.

**3. Allow for your position.** A long position moves both quotes down, so that you're more likely to sell. A short position moves them up.

```
centre = fair - skew_per_lot * position
```

**4. Round away from the centre** to whole ticks, so that you never quote closer than you meant to:

- The bid is `centre - half_spread`, rounded down.
- The ask is `centre + half_spread`, rounded up.

Down means towards minus infinity, and up means towards plus infinity, for negative prices too.

**5. Don't move for small changes.** Moving an order sends it to the back of the queue at its new price. Take each side on its own. If your last quote on that side is within `tolerance` ticks of the new price, keep the old price.

Your last quote is what the previous call to `quote` for this instrument returned, after all of these steps. If that side had a quantity of 0, or there was no previous call, there's no old price to keep.

**6. Don't trade at once.** The bid is at most `best.ask - 1`, and the ask is at least `best.bid + 1`. This applies to a price kept in step 5 too.

**7. Choose the quantity.** It's `size`, or less if a full fill would take the position past `max_position` in that direction:

- The bid can buy at most `max_position - position`.
- The ask can sell at most `max_position + position`.

If a side has no room, it has no quote: return `Quote{}` for it, with a price of 0. The other side isn't affected.

### `on_fill`

Records a trade of yours. The position goes up when you buy, and down when you sell. It can go past `max_position`, if fills arrive that you didn't expect. This doesn't change your last quote.

### `position` and `pnl`

`position` is in lots, and negative when you're short. `pnl` is the profit so far if the position were closed at the price `mark`: the cash from all your sales, minus the cash spent on all your purchases, plus `position * mark`.

## Constraints

- `half_spread` is greater than `tolerance`, so keeping old prices can't make your own two quotes cross. The other parameters are 0 or more.
- Prices and quantities are small enough for a `double` to hold every product exactly.
- One thread only.

## Example

With the default parameters:

```cpp
Strategy s(1, {});
const Bbo best{.bid = 100, .ask = 104, .bid_qty = 30, .ask_qty = 10};

s.quote(0, best, true);              // fair is 103: bid 101 x 10, ask 105 x 10
s.on_fill(0, Side::buy, 101, 45);    // the centre is now 102.1
s.quote(0, best, true);              // bid 101 x 5, ask 105 x 10
```

After the fill, steps 3 and 4 give a bid of 100 and an ask of 104. Both are within 1 tick of the last quotes, so the old prices stay. There's only room to buy 5 more.

## Why this matters

Real market making strategies have better estimates of the fair price, but they have this shape: a fair price, a spread, an adjustment for the position, and limits. "How would you quote this, and what changes once you're long?" is a common question in quant trading and developer interviews.

The rounding and the tolerance look like details, but they decide how you do in practice. A strategy that moves its orders at every tick is always last in the queue, so it's mostly filled when the price is about to go against it.
