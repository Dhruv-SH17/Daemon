## Task

Find where a function is zero, using its derivative when that helps.

```python
def solve(f, df, lo: float, hi: float) -> float:
```

`f` is continuous and `df` is its derivative.

## Requirements

- If `f(lo)` and `f(hi)` are both above 0 or both below it, raise `ValueError`. If either is exactly 0, return that point.
- Otherwise return an `x` within `1e-9` of a root between `lo` and `hi`.
- **Never** call `f` or `df` outside `[lo, hi]`. They may not be defined there.
- `df` can return 0, or be misleading far from the root.
- Call `f` at most 100 times in all.
- For `x² - 2` between 0 and 2, call `f` at most 15 times. Bisection alone needs about 30.

`lo < hi`, both are between -1,000 and 1,000, and every root in the tests is crossed at a slope that isn't close to 0.

## Example

`solve(lambda x: x * x - 2, lambda x: 2 * x, 0, 2)` returns about 1.41421356.
