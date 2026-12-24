## Task

A price series has gaps, marked by NaN. Fill each one with the latest price before it, unless that price is too old. Use NumPy only, and no loop.

```python
def fill_forward(x: np.ndarray, limit: int) -> np.ndarray:
```

## Requirements

- Replace a NaN with the closest earlier value that isn't NaN, if it's at most `limit` positions back. Otherwise it stays NaN.
- NaN at the start, with no value before it, stays NaN.
- Return a new `float64` array. Don't change `x`.
- `x` is a one-dimensional `float64` array, and may be empty. `limit` is at least 0, and can be larger than the array.
- It must be faster than a Python loop on 1,000,000 values.

## Example

```python
fill_forward(np.array([np.nan, 5.0, np.nan, np.nan, np.nan, 7.0]), limit=2)
# nan, 5, 5, 5, nan, 7
```
