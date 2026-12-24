## Task

Many intraday features need the time since the market opened. Compute it for a column of UTC times.

```python
def seconds_since_open(time: pd.Series) -> pd.Series:
```

## Requirements

- `time` has a dtype of `datetime64[unit, UTC]`, where `unit` can be `s`, `ms`, `us` or `ns`.
- For each time, return the number of seconds since 09:30 in New York (`America/New_York`) on the **same New York date**. It's negative before 09:30.
- The result is a new `float64` Series with the same index and name as `time`. Fractions of a second are kept, to within 1e-6.
- A missing time gives NaN.
- All times are between 04:00 and 20:00 in New York. `time` may be empty. Don't change it.

## Example

| UTC | New York | Result |
|---|---|---|
| 2026-01-05 14:30:01.5 | 09:30:01.5 | 1.5 |
| 2026-07-06 13:29:00 | 09:29:00 | -60.0 |

New York is 5 hours behind UTC in winter, and 4 in summer.
