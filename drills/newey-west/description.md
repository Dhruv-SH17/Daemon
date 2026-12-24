## Task

Ordinary standard errors assume that the errors of a regression are independent, with the same variance. Neither is usually true of returns. Compute standard errors that still work when volatility changes, and when errors up to `lags` steps apart are related.

```python
def newey_west(X: np.ndarray, y: np.ndarray, lags: int) -> tuple[np.ndarray, np.ndarray]:
    """Returns (coefficients, standard errors)."""
```

## Requirements

- `X` has shape `(n, k)` and `y` has shape `(n,)`, both `float64`, without NaN. Rows are in time order. Use `X` as it is: if the caller wants an intercept, it already has a column of ones. Don't change the inputs.
- The coefficients are ordinary least squares. The residuals are `e = y - X b`.
- Let `u_t` be row `t` of `X` times `e_t`, as a column. Then:

```
G_l = sum over t of  u_t u_(t-l)'          for each t that has a row l steps before it
S   = G_0 + sum for l = 1 to lags of  w_l × (G_l + G_l')
w_l = 1 - l / (lags + 1)
V   = (X'X)⁻¹ S (X'X)⁻¹
```

- The standard errors are the square roots of the diagonal of `V`. Don't apply any small-sample correction.
- With `lags = 0`, only `G_0` is left. Those are White's standard errors, which allow for changing volatility only.

## Constraints

- `0 <= lags < n` and `k < n`. The columns of `X` are independent, and well-behaved enough that you may use `X'X`.
- Results must be within 1e-7.

## Example

With only a constant, the coefficient is the mean, and the result is its standard error:

```python
X = np.ones((6, 1))
y = np.array([1.0, 2.0, 3.0, 3.0, 2.0, 1.0])
newey_west(X, y, lags=0)    # ([2.0], [0.3333333])
newey_west(X, y, lags=1)    # ([2.0], [0.3726780])
```

Neighbouring values are alike, so there's less information here than in 6 independent values, and the error is larger.
