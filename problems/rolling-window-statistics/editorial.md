## Approach

Let `total[k]` be the sum of the first `k` values. The sum of any slice is then one subtraction, `total[end] - total[start]`, whatever its length. Three such totals are enough: the count of values present, their sum and the sum of their squares.

Missing values become 0 in the sums, and the count keeps them from being treated as real zeros. At the start, `np.maximum(end - window, 0)` cuts the window short.

## The trap

The variance is `(sum of squares - sum² / n) / (n - 1)`. With prices near 1,000,000, the running total of squares reaches 5e15 after 5,000 values. A `double` holds about 16 digits, so at that size its values are about 1 apart, and the variance you want may be 1. The answer is wrong, and can be negative.

Variance doesn't depend on where zero is. So subtract the overall mean first, and the squares are at most 10,000 each. Clip at 0 for what little error is left.

This isn't a complete cure. If a price drifts a long way from its mean, or the series is very long, the totals grow again. Then split the series into blocks and centre each one, or use a streaming method that adds and removes one value at a time, as pandas does in compiled code.

## Alternatives

- `np.lib.stride_tricks.sliding_window_view(x, window).mean(axis=1)` is neat, uses no extra memory for the view, and is accurate. But it does `n * window` work, so it's only good for short windows.
- `pd.Series(x).rolling(window, min_periods=min_count)` gives the same answer. Say so in an interview, and then be ready to explain how it works.

## Complexity

O(n) time and memory, for any window.

## Follow-up questions

- **How would you do a rolling maximum?** Cumulative sums don't help, because a maximum can't be undone. Use a monotonic queue, as in [Rolling High and Low](/problems/sliding-window-max).
- **What if an infinity gets in?** Every later total is infinite or NaN, so one bad value ruins the rest of the series. Clean the data first.
- **How do you make it live?** Keep the last `window` values in a ring buffer, and use Welford's method with removal.
