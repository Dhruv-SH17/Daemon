## Task

A spread between two stocks seems to return to its average. How fast? Fit an AR(1) model by least squares:

```text
x[t+1] = c + phi * x[t] + noise
```

```python
class Fit(NamedTuple):
    phi: float
    mean: float
    half_life: float


def fit_ar1(x: np.ndarray) -> Fit:
```

## Requirements

- `phi` is the slope of the ordinary least squares regression of `x[1:]` on `x[:-1]`, **with an intercept** `c`.
- `mean` is the level that the model returns to: the value that maps to itself when there's no noise.
- `half_life` is the number of steps, usually not whole, until the expected distance from the mean is half of what it is now.
- If `phi >= 1`, the series doesn't come back: `mean` is NaN and `half_life` is infinity.
- If `phi <= 0`, the series jumps to or past its mean in one step. `half_life` is 0, and `mean` is as usual.
- With fewer than 3 values, or if all the values in `x[:-1]` are the same, there's nothing to fit. All three are NaN.
- `x` is a `float64` array with no missing values. It may be a small spread on top of a large level, such as 1,000,000. Don't change it.
- Results must be within a relative error of 1e-6. The tests avoid a `phi` within 1e-6 of 0 or 1.

## Example

```python
fit_ar1(np.array([18.0, 14.0, 12.0, 11.0]))
# phi = 0.5, mean = 10, half_life = 1
```

The distances from 10 are 8, 4, 2 and 1.
