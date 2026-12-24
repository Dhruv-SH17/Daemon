## Approach

1. Convert to New York time, then drop the zone. What's left is the time on the wall clock, so the date and the time since 09:30 are plain arithmetic.
2. The bar number is the time since the open, divided by the width and rounded down. A trade at 16:00:00 would land one past the end, so clip it to the last bar.
3. Group by date and bar number.
4. `reindex` to the product of the dates and all bar numbers. That creates the empty bars. The sessions have the same number of bars, so the product is exactly what's needed.
5. Fill `close` forward **within each date**, then use it for the other prices of the empty bars.
6. Work out the labels, and add the zone back.

Dropping the zone is safe here because clocks change at 02:00, never during a session. For a market that trades at night, a wall-clock time can happen twice, and you'd have to work in UTC.

## Why not `resample`?

`trades.set_index("time").resample("5min").ohlc()` is good for a quick look. But it makes bars for every night and weekend, puts 16:00:00 in a bar of its own, and starts its bars from midnight unless you set `origin` or `offset`. By the time you've repaired all that, grouping is simpler.

## Mistakes to avoid

- **A fixed offset of 5 hours.** It's wrong for about two thirds of the year.
- **Filling forward without `groupby`.** Yesterday's close appears in this morning's first bars.
- **Filling `open` forward by itself.** An empty bar's open must be the previous close, not the previous open.

## Complexity

O(n + bars), as the trades are already sorted.

## Follow-up questions

- **When can a strategy use the bar labelled 09:30?** Only from 09:35, for 5-minute bars. Shift the signal by one bar, or label bars by their end.
- **How would you handle half days and holidays?** Take the open and close of each date from an exchange calendar, and build each session's bars from that.
- **Would you fill empty bars at all?** It depends on the use. Returns from filled bars are 0, which makes volatility look lower. Keeping the `trades` column lets the user decide.
