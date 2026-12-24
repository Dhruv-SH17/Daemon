## Prerequisites

- `groupby`, `transform` and time units: [pandas for market data](/learn/pandas-for-market-data)

## Task

You're given trades that were merged from several sources. Clean them, so that research code can use them without surprises.

```python
def clean(raw: pd.DataFrame) -> pd.DataFrame:
```

`raw` has these columns:

| Column | Type | Contents |
|---|---|---|
| `seq` | `int64` | The exchange's sequence number, unique for each symbol |
| `time` | `int64` | Time since 1970 in UTC, in seconds, milliseconds, microseconds or nanoseconds, depending on the source |
| `symbol` | `str` | May have spaces around it, be in lower case, or be missing |
| `price` | `float64` | May be missing |
| `size` | `int64` | Number of shares |

## Requirements

Apply these rules **in this order**. Each one sees only the rows that the earlier ones kept.

1. **Symbols.** Remove spaces from both ends and change to upper case. Drop rows where the symbol is missing or empty.
2. **Times.** Work out the unit from the size of the number: below 10^11 it's seconds, below 10^14 milliseconds, below 10^17 microseconds, and otherwise nanoseconds.
3. **Impossible values.** Drop rows whose price is missing, infinite, 0 or negative, or whose size is 0 or negative.
4. **Duplicates.** When rows have the same symbol and `seq`, keep the one that comes first in the file, even if the others differ.
5. **Order.** Sort by symbol, then time, then `seq`.
6. **Wrong units.** Some sources send prices in cents. Take the median price of each symbol. A price more than 50 times the median is divided by 100. A price less than 1/50 of the median is multiplied by 100. Use the same median for every row of the symbol, from before any are changed.
7. **Bad prints.** Compare each price with the median of the 5 rows before it, for the same symbol, or all of them if there are only 3 or 4. Drop the row if it's more than 10% away from that median, above or below. With fewer than 3 rows before it, keep it. All the comparisons use the prices from after rule 6, including rows that this rule drops.

Return a new DataFrame with the columns `time`, `symbol`, `price`, `size` and `seq`, in that order. `time` has dtype `datetime64[ns, UTC]`, and the others keep their types. The index is 0, 1, 2 and so on. Don't change `raw`.

## Constraints

- `raw` may be empty, and its index can be anything, including repeated values.
- Times are between 2001 and 2100, and are never negative. No nanosecond may be lost.
- There can be 1,000,000 rows, so don't take one row at a time.

## Example

| seq | time | symbol | price | size |
|---|---|---|---|---|
| 2 | 1767605401 | `" abc"` | 10.1 | 100 |
| 1 | 1767605400500 | `"ABC"` | 10.0 | 200 |
| 1 | 1767605400500 | `"ABC"` | 10.0 | 200 |
| 3 | 1767605402 | `"ABC"` | 1020.0 | 50 |
| 4 | 1767605403 | `"ABC"` | -1.0 | 50 |

becomes

| time | symbol | price | size | seq |
|---|---|---|---|---|
| 2026-01-05 09:30:00.500 | ABC | 10.0 | 200 | 1 |
| 2026-01-05 09:30:01 | ABC | 10.1 | 100 | 2 |
| 2026-01-05 09:30:02 | ABC | 10.2 | 50 | 3 |

The median is 10.1, so 1020 is over 50 times too high, and is taken to be in cents.

## Why this matters

Data work is a large part of a quant developer's job, and take-home tasks often start with a file like this one. A strategy tested on bad prints looks wonderful, because it buys at prices that never existed.

The order of the rules matters as much as the rules. Being able to say exactly what you removed, and why, is what makes the result something other people can rely on.
