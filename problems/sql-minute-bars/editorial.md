## Approach

1. **Make the calendar.** A recursive CTE counts from the first minute to the last.
2. **Make the real bars.** `max`, `min` and `sum` are easy. For the open and close, `first_value` in both directions puts the same value on every row of the minute, and `min` then picks it up.
3. **Join the calendar to the bars.** Starting from the calendar with a left join gives a row for each empty minute.
4. **Carry the close forward.**

## Carrying a value forward

`count(close)` ignores NULLs, so a running count only goes up at a real bar:

```
minute  571   572   573   574
close   10.5  NULL  NULL  10.7
bar     1     1     1     2
```

Each number now marks one real bar and the empty ones after it, so the first close in the group is the one to carry. Some databases have `last_value(close IGNORE NULLS)`, which does it in one step. SQLite and older PostgreSQL versions don't.

## The details

- **`last_value` is a trap.** The default frame ends at the current row, so `last_value(price) OVER (... ORDER BY ts)` gives the current price. Reverse the order and use `first_value`.
- **The recursion stops** when its `WHERE` returns no rows. PostgreSQL has `generate_series` for this.
- **Bars start at the first trade.** Before it, there's no price to carry. Filling from a later trade would use the future.

## Complexity

O(T log T + S × M), for T trades, S symbols and M minutes.

## Follow-up questions

- **Should a daily volatility use the filled bars?** Be careful. Empty bars add returns of zero, which pulls the volatility down for thinly traded symbols.
- **How would you store this for a year?** Only store real bars, and fill the holes when reading. Most minutes of most symbols are empty.
- **What about 5-minute bars?** Build them from the 1-minute bars: first open, highest high, lowest low, last close and total volume. A VWAP can't be combined like that unless you keep the total money too.
