## Task

You hedge one instrument with another. After every new pair of prices, you want the regression line of `y` on `x` over the latest `window` pairs.

```python
class RollingRegression:
    def __init__(self, window: int) -> None: ...
    def update(self, x: float, y: float) -> tuple[float, float]:
        """Adds a point, and returns (slope, intercept)."""
```

## Requirements

- The fit is ordinary least squares of `y` on `x`, with an intercept, over the latest `window` points including the new one. Until there are `window` points, use all of them.
- With a single point, return `(nan, nan)`.
- **Speed:** the work for each update mustn't depend on `window`. A test makes 200,000 updates with a window of 100,000, within the 10 second limit.
- **Accuracy:** the tests have prices around 50,000 that move by about 1 at a time. The slope must be within 1e-6, and the line's value at the latest `x` must be too.

## Constraints

- `window` is at least 2. Inputs are finite floats.
- Whenever the window has 2 or more points, their `x` values aren't all equal.

## Example

```python
r = RollingRegression(window=3)
r.update(1.0, 2.0)    # (nan, nan)
r.update(2.0, 4.0)    # (2.0, 0.0)
r.update(3.0, 9.0)    # (3.5, -2.0)
r.update(4.0, 5.0)    # (0.5, 4.5)      the first point has left
```
