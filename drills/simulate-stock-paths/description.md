## Task

Simulate geometric Brownian motion, `dS = drift * S dt + vol * S dW`, from random numbers that you're given.

```python
def stock_paths(spot: float, drift: float, vol: float, years: float, normals: np.ndarray) -> np.ndarray:
```

`normals` has one row for each path and one column for each time step. Its entries are independent standard normals.

## Requirements

- The steps divide `years` equally.
- Return an array with the same number of rows and **one more column**. The first column is `spot`, and column `k` is the price after `k` steps.
- Step `k` of a path uses column `k - 1` of `normals`.
- Use the **exact** solution for each step, not the approximation `S + dS`. The distribution of the final price must not depend on the number of steps.
- Don't change `normals`, and don't loop over paths.

## Example

With `spot = 100`, `drift = 0.05`, `vol = 0.2`, `years = 1` and `normals = [[0.0]]`, the result is `[[100, 103.045]]`, since `100 * exp(0.05 - 0.02) = 103.045`.
