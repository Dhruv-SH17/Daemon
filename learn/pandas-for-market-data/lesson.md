pandas is how most trading data gets looked at: load it, clean it, join it, group it. Practical interview rounds use it for the same reason. Each step is short, and each has a way to go wrong that you won't notice unless you check.

This lesson uses pandas 3.1. A lot of advice online is for older versions, and some of it is now wrong.

## The index lines things up

Every Series and DataFrame has an **index** of labels. Arithmetic matches labels, not positions:

```python
a = pd.Series([1, 2], index=["x", "y"])
b = pd.Series([1, 2], index=["y", "z"])
a + b            # x: NaN, y: 3, z: NaN
```

Assigning a column does the same. That's useful for dates, and a trap after sorting or filtering, when the labels are out of order. Two habits help: call `reset_index(drop=True)` when the labels mean nothing, and use `to_numpy()` when you want positions.

Labels can repeat. Lining up two tables with repeated labels can create extra rows, or fail.

## Grouping

```python
g = trades.groupby("symbol")["size"]
g.sum()                  # one row for each symbol
g.transform("sum")       # one row for each trade, with its symbol's total
```

Use `agg` for a summary, and `transform` to add a column to the original. `shift`, `diff`, `cumsum` and `ffill` also work by group and keep the original rows. On a table with many symbols, nearly every "previous row" needs a `groupby` first, as in [Returns by Symbol](/drills/returns-by-symbol).

Rows with a missing key are dropped, unless you pass `dropna=False`.

## Joining on time

The most useful function for market data finds the latest quote for each trade:

```python
pd.merge_asof(trades, quotes, on="time", by="symbol",
              tolerance=pd.Timedelta("1s"), allow_exact_matches=False)
```

- Both tables must be sorted by `time`, over all symbols together.
- By default, a quote at the **same** time counts. If the trade may have caused it, turn that off.
- `tolerance` rejects quotes that are too old.
- Both time columns must have the same unit.

[Classify Trades as Buys or Sells](/problems/classify-trades) uses all of this.

For an ordinary `merge`, watch for repeated keys. Two rows on each side with the same key give four. Pass `validate="one_to_one"` or `"many_to_one"`, and pandas raises an error instead.

## Times

**Units.** A time column counts seconds, milliseconds, microseconds or nanoseconds. pandas 3 picks microseconds when it reads ordinary text, where older versions always used nanoseconds:

```python
t = pd.to_datetime(["2026-01-05 09:30"])
t.dtype                  # datetime64[us]
t.astype("int64")        # 1767605400000000, in microseconds
```

So old code that divides by `1e9` is now wrong by a factor of 1,000. Use `dt.total_seconds()` for durations, and `astype("datetime64[ns]")` when you need a certain unit.

**Zones.** Store times in UTC. Convert when you need the trading day:

```python
local = df["time"].dt.tz_convert("America/New_York")
```

`tz_localize` says which zone a plain time is in. `tz_convert` changes from one zone to another. New York opens at 14:30 UTC in winter and 13:30 in summer, so a fixed offset is wrong for much of the year. Try [Seconds Since the Open](/drills/seconds-since-the-open).

## Bars

```python
bars = trades.set_index("time")["price"].resample("5min").ohlc()
```

Each bar is labelled with its **start**, and includes the start but not the end. The bar labelled 09:30 isn't complete until 09:35, so a signal that uses it at 09:30 sees the future. Shift by one bar, or pass `label="right"`.

Empty bars have NaN prices, and `sum` gives them a volume of 0. The names for hours, minutes and seconds are `h`, `min` and `s`. The old `H` and `T` no longer work.

## Missing data

`sum` and `mean` skip NaN. The sum of nothing but NaN is 0, unless you pass `min_count=1`. An integer column turns into `float64` as soon as a join leaves a gap in it.

`ffill` carries the last value forward. Fill prices, but never volumes or returns, and set a `limit`: a price from an hour ago isn't a price. **Never fill backwards in research.** `bfill` puts tomorrow's price into today.

`pct_change` no longer fills gaps. The result is NaN next to each one, so the move across the gap is lost.

## Copies

Since pandas 3, anything you select behaves as a copy, and changing it never changes the original. This is called **copy-on-write**, and it's cheap, as the data is only copied when you write.

```python
df[df["size"] > 100]["flag"] = 1       # does nothing to df, and warns
df.loc[df["size"] > 100, "flag"] = 1   # right
```

`SettingWithCopyWarning` is gone, and you don't need `.copy()` to avoid it. Arrays from `to_numpy()` are often read-only. Pass `copy=True` if you want to write to one.

## Speed

Multiplying two columns of 100,000 rows, on one laptop:

| Code | Time |
|---|---|
| `iterrows` | 1,540 ms |
| `apply(axis=1)` | 950 ms |
| `itertuples` | 39 ms |
| `df["p"] * df["q"]` | 0.3 ms |

`groupby(...).apply(f)` calls a Python function for each group. For a VWAP of 5,000 groups it took 830 ms, and 57 ms as two sums. Look for a way to turn your question into sums, counts, shifts and joins.

## Common mistakes

- **Not counting rows** before and after each join and filter.
- **`shift` or `rolling` over several symbols** without `groupby`.
- **`sort_values` with equal times.** The order can change. Pass `kind="stable"`.
- **Joining on the date of a UTC time.** An evening trade in New York is already on the next date.

## In an interview

Look at the data first: `head`, `dtypes`, the number of rows, missing values and duplicates. State your assumptions about ties, gaps and time zones as you go. Check one symbol by hand at the end. Explaining why a join gave more rows than you expected impresses more than remembering an argument's name.
