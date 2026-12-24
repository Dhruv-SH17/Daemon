## Task

Fit `y = b0 + b1 × x1 + ... + bk × xk` by least squares, and say how far each coefficient can be trusted.

```python
class Fit(NamedTuple):
    coef: np.ndarray         # the intercept first, then one for each column of X
    std_error: np.ndarray    # in the same order
    t_stat: np.ndarray       # in the same order
    r_squared: float


def least_squares(X: np.ndarray, y: np.ndarray) -> Fit:
```

## Requirements

- `X` has shape `(n, k)` and `y` has shape `(n,)`, both `float64`, without NaN. `X` has no column for the intercept: you add it. Don't change the inputs.
- The variance of the errors is estimated as the sum of squared residuals over `n - k - 1`. The standard errors are the ordinary ones, which assume that the errors are independent and have the same variance.
- `t_stat` is `coef / std_error`.
- `r_squared` is 1 minus the sum of squared residuals over the sum of squared distances of `y` from its mean. Return it as a plain Python float.
- **Accuracy:** in one test, two columns are the same except for differences of about 1 part in 10 million. All results must still be within a relative error of 1e-5.

## Constraints

- `k` is at least 1, and `n` is at least `k + 2`.
- No column is an exact combination of the others and the intercept. `y` isn't constant, and the fit isn't perfect.

## Example

```python
X = np.array([[-2.0], [-1.0], [0.0], [1.0], [2.0]])
y = np.array([-3.0, -1.0, 1.0, 1.0, 4.0])
least_squares(X, y)
# coef       0.4, 1.6
# std_error  0.3265986, 0.2309401
# t_stat     1.2247449, 6.9282032
# r_squared  0.9411765
```
