## Approach

**Reduce the prices to moves.** Drop the missing prices, take differences, then drop moves that are too long. What's left is a table of squared returns, lengths and end times.

**Notice that the ratio doesn't age.** When time passes without a new move, every weight shrinks by the same factor. It appears above and below the line, so it cancels. The estimate therefore only changes when there's a move, and `ffill` fills in all the other rows.

**Use weighted means.** `ewm(halflife=..., times=...).mean()` gives `sum(w * x) / sum(w)`. With the same weights for both columns, `sum(w)` cancels as well, and the ratio of the means is the ratio of the sums.

## Why the obvious way fails

You can write the weighted sum as `exp(-k * t) * cumsum(exp(k * end) * x)`, which has no loop. But `exp` overflows a `double` once `k * t` is above 709, which is about 1,000 half-lives. With a half-life of 10 seconds, that's under 3 hours. The result turns into NaN in the afternoon.

The running form never has this problem, because it only ever multiplies by numbers up to 1:

```python
top = top * decay + r * r
bottom = bottom * decay + d
```

In plain Python it takes a second or so for a million rows. If pandas didn't have it, you'd write this loop with Numba or in C++. Some things aren't meant to be vectorised.

## Why divide by time?

The variance of a random walk grows with time, so `r²` alone means nothing without `d`. Averaging `r² / d` looks similar, but is much worse. A move over a microsecond has a tiny `d`, so a single tick can dominate the estimate, and repeated times divide by 0. Dividing the sums gives each move a weight that fits its length.

## Complexity

O(n) time and memory.

## Follow-up questions

- **What does the bid-ask bounce do?** Trade prices jump between the bid and the ask without the value moving, and at high frequency that's most of the measured variance. Use midpoints, or sample less often.
- **How do you choose the half-life?** Test how well each one predicts the variance of the next period, on data you didn't use to choose it.
- **What about the overnight move?** It's a real risk, but not part of the volatility during the day. Model it separately.
