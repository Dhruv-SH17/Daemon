## Task

Write the Cholesky factorisation: given a matrix `A`, find the lower triangular matrix `L` with `L @ L.T == A`.

```python
def cholesky(a: np.ndarray) -> np.ndarray:
```

## Requirements

- `a` is a symmetric `float64` matrix with 1 to 100 rows. Don't change it.
- Return a new `float64` matrix with zeros above the diagonal, and positive numbers on it.
- If the number under a square root is `1e-10` or less, raise `ValueError`. The matrix isn't positive definite, so it can't be the covariance of assets that are all different.
- Don't use `numpy.linalg`.

## Example

`[[4, 2], [2, 5]]` gives `[[2, 0], [1, 2]]`.
