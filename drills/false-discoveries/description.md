## Task

You've tested many signals, and have a p-value for each. Pick the ones to keep with the **Benjamini-Hochberg** procedure, which limits the expected share of false signals among those you keep to `q`.

```python
def discoveries(p_values: np.ndarray, q: float) -> np.ndarray:
```

1. Sort the `m` p-values from smallest to largest.
2. Find the **largest** rank `k`, counting from 1, whose p-value is at most `q * k / m`.
3. Keep the tests ranked 1 to `k`, even if some of them are above their own limit. If there's no such `k`, keep none.

## Requirements

- Return a new `bool` array in the **original order**, True for the tests to keep.
- NaN marks a test that couldn't be run. It's never kept, and it doesn't count in `m`.
- `p_values` is a `float64` array, possibly empty, with values from 0 to 1 or NaN, in any order. Values may repeat. `q` is between 0 and 1. Don't change the input.
- Unless a p-value is 0, the tests never put it so close to a limit that rounding matters.

## Example

```python
discoveries(np.array([0.2, 0.025, 0.9, 0.001, 0.028]), 0.05)
# [False, True, False, True, True]
```

The limits are 0.01, 0.02, 0.03, 0.04 and 0.05. The second smallest, 0.025, is above its limit of 0.02. But the third, 0.028, is below 0.03, so the first three are kept.
