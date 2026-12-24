## Task

A **drawdown** is a fall from the highest value so far, as a fraction of that value. Find the worst one in a series of account values, without a loop.

```python
def worst_drawdown(equity: np.ndarray) -> tuple[float, int, int]:
    """Returns (depth, peak, trough)."""
```

## Requirements

- `depth` is the largest value of `1 - equity[t] / max(equity[0..t])`, over all positions `t`.
- `trough` is the first position with that depth.
- `peak` is the **first** position with the highest value in `equity[0..trough]`.
- If the values never fall, return `(0.0, 0, 0)`.
- Return a plain `float` and two plain `int`s.
- `equity` is a `float64` array with at least one value. All values are above 0, and none are missing. Don't change it.
- It must be at least twice as fast as a Python loop on 1,000,000 values.

## Example

```python
worst_drawdown(np.array([100.0, 120.0, 90.0, 130.0, 104.0]))
# (0.25, 1, 2): from 120 to 90
```

The later fall, from 130 to 104, is only 20%.
