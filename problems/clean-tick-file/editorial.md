## Approach

Turn each rule into one or two lines, in order. Every step takes a DataFrame and gives a DataFrame, so you can check the row count after each one and report what was removed.

- **Times.** `np.select` picks a multiplier for each row. Keep everything in `int64`. A time in nanoseconds is about 1.8e18, and a `float64` is only exact up to 9e15, so going through floats can shift a time by up to 128 nanoseconds.
- **Duplicates before sorting.** "First in the file" means nothing once the rows are sorted.
- **Units.** `transform("median")` returns one value per row, lined up with the original. The median isn't moved by a few bad prices, unlike the mean.
- **Bad prints.** Shift within each symbol first, then take a rolling median. The window then ends at the previous row, and never crosses from one symbol to another.

## Mistakes to avoid

- A rolling window that includes the row itself. A bad print then helps to excuse itself.
- `df.rolling(5)` or `shift(1)` without `groupby`. The first rows of each symbol are compared with the last ones of another.
- Forgetting `reset_index`. Later steps line up rows by index, and with repeated values they fail or silently mix rows.

## Is this a good set of rules?

It's a precise one, which is what matters for reproducing results. It still has weaknesses worth raising. A real move of over 10% gets dropped until the median catches up: after a jump, the next 2 rows go as well. The median in rule 6 uses the whole file, so it looks into the future. That's fine for fixing units, and wouldn't be fine in a trading signal.

## Complexity

O(n log n) for the sort. The rest is linear, since the rolling window has a fixed size.

## Follow-up questions

- **How would you show that the cleaning is right?** Count what each rule removed for each symbol and day, and look at the days with the most. Compare daily volume with an official source.
- **Would you delete the rows?** In production, keep the raw file, and add a column with the reason. Someone will ask.
- **What if the file doesn't fit in memory?** Split it by symbol and day, which these rules allow apart from the median, and clean each part.
