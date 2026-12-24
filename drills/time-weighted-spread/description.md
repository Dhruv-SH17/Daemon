## Task

A plain average of the spread over all quotes counts a busy second far more than a quiet minute. Weight each spread by the time it was in force.

```python
def time_weighted_spread(quotes: pd.DataFrame, end: pd.Timestamp) -> pd.Series:
```

`quotes` has the columns `time` (`datetime64[ns]`), `symbol` (`str`), and `bid` and `ask` (`float64`). It's sorted by time. `end` is the end of the session, and no quote is later than that.

## Requirements

- Each quote is in force from its own time until the time of the symbol's next quote. The symbol's last quote is in force until `end`.
- The result for a symbol is `sum(spread * duration) / sum(duration)`, where the spread is `ask - bid`.
- If bid or ask is NaN, there was no two-sided quote during that time. Leave that time out of both sums. The row still ends the quote before it.
- Where the durations add up to 0, the result is NaN.
- With equal times, the later row replaces the earlier one, which lasted no time at all.
- Return a `float64` Series named `spread`. The index holds every symbol in `quotes`, sorted, with dtype `str` and the name `symbol`.
- `quotes` may be empty or have any index. Don't change it.

## Example

With `end` at 10:00:10:

| time | symbol | bid | ask |
|---|---|---|---|
| 10:00:00 | A | 10.00 | 10.02 |
| 10:00:08 | A | 10.00 | 10.12 |

The spread is 0.02 for 8 seconds, and 0.12 for 2. The result is 0.04, whereas a plain average gives 0.07.
