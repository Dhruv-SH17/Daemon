`shift(-1)` within each symbol gives the time of the next quote, and `fillna(end)` closes the last one. After that, it's a ratio of two sums.

- **Missing quotes:** `spread * seconds` is NaN for those rows, and `sum` skips NaN. The duration isn't NaN though, so it must be set to 0 too. Otherwise the time counts below the line but not above, and the average comes out too low.
- **Dropping the missing rows first is wrong as well.** The quote before would then seem to last until the next complete one.
- **`shift` without `groupby`** ends each quote at the next row of any symbol.

It's O(n), plus sorting the symbols.

The same pattern gives a time-weighted position, inventory or queue size: anything that stays the same until the next event.

Say it aloud: "Quotes are a state, not events, so I weight them by time. Trades are events, so I weight them by size."
