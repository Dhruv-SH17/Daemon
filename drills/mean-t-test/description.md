## Task

You have a strategy's profit for each day. Is the average different from zero by more than luck would explain?

```python
def mean_test(profits: np.ndarray) -> tuple[float, float, float, float]:
    """Returns (mean, standard error, t-statistic, p-value)."""
```

## Requirements

- `profits` is a one-dimensional `float64` array. NaN marks a day without data. Leave those days out completely, so they don't count towards `n`. Don't change the array.
- The **standard error** is the sample standard deviation, which divides by `n - 1`, over `sqrt(n)`.
- The **t-statistic** is the mean over the standard error.
- The **p-value** is two-sided, and uses the standard normal distribution: the chance that a normal value with mean 0 and SD 1 is at least as far from 0 as `t`, in either direction.
- The p-value must have a **relative** error below 1e-6, even when it's as small as 1e-100.
- Return four plain Python floats.
- Raise `ValueError` if there are fewer than 2 values that aren't NaN. Otherwise, you may assume that they aren't all equal.

## Example

```python
mean_test(np.array([3.0, -1.0, np.nan, 2.0, 0.0]))
# mean     1.0
# error    0.9128709   the SD is 1.8257419, and n is 4
# t        1.0954451
# p-value  0.2733217
```
