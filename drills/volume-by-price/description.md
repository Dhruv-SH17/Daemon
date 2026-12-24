## Task

A volume profile shows how much was traded at each price. Build one with NumPy, without a loop.

```python
def volume_by_price(price: np.ndarray, size: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Returns (prices, volumes)."""
```

## Requirements

- `price` is in ticks. Both inputs are `int64` arrays of the same length, one item for each trade, and may be empty.
- `prices` holds each price that occurs, once, in rising order. `volumes` holds the total size at each.
- Both results are `int64` arrays, and must be **exact**. Totals can be as large as 2^62.
- Prices can be negative, and far apart, such as 5 and 10^15.
- Don't change the inputs.
- It must be faster than a Python loop over the arrays on 1,000,000 trades.

## Example

```python
volume_by_price(np.array([101, 100, 101]), np.array([5, 7, 1]))
# prices:  100, 101
# volumes:   7,   6
```
