## Approach

Put `weights` in the same order as `prices`, then every step is arithmetic on whole tables.

The one line that matters most is `held = target.shift(1)`. The weights chosen at yesterday's close earn today's return. The `target` without a shift is only used for trading, at the end of the day.

Drift is what separates a careful backtest from a rough one. A simpler version charges for `abs(target - held)`. That says a portfolio with constant weights never trades, when in fact it sells a little of every winner and buys every loser each day.

## Mistakes to avoid

- **No shift**, which is look-ahead. Or **two shifts**, one in each table, which delays the strategy by a day.
- **`pct_change()` on prices with gaps.** Since pandas 3 it doesn't fill them, so the move across a gap is lost, and a gain can vanish. Fill forward first.
- **Going to NumPy before lining up the columns.** pandas matches labels when it multiplies two tables, and `to_numpy()` gives that up.

## Is it realistic?

It assumes you can compute a signal from the closing price and also trade at it. People do this with closing auctions, using a price from just before. The cautious test is to delay the weights by one more day. If the profit disappears, it probably wasn't there.

It also leaves out borrowing costs, the cost growing with trade size, and symbols that were delisted, whose last price is carried forward here for ever.

## Complexity

O(days * symbols) in time and memory.

## Follow-up questions

- **How would you test for look-ahead?** Change all prices after some day, and check that nothing changes before it. That works for the signal as well.
- **The Sharpe ratio is 6. What do you do?** Look for a mistake: look-ahead, survivors only, or costs too low. Then see if the profit comes from a few days or symbols.
- **When is a loop over days better?** When today's decision depends on the result so far, as with stop losses or limits on losses. The state then has to be carried from day to day.
