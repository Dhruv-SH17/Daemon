## Task

Find the first principal component of a table of returns.

```python
def main_factor(returns: np.ndarray) -> tuple[np.ndarray, float]:
```

`returns` has one row for each day and one column for each asset, with at least 3 rows and 2 columns.

## Requirements

Return `(weights, share)`:

- `weights` has one number for each asset. It's the eigenvector of the sample covariance matrix (dividing by the number of days minus 1) with the largest eigenvalue.
- Scale it so that the sum of its **squares** is 1, and choose the sign so that the sum of its entries is positive.
- `share` is the largest eigenvalue divided by the sum of all of them: the fraction of the total variance that this factor explains.

You can use `numpy.linalg`. The tests only use returns with a clear largest eigenvalue, and weights whose sum isn't close to 0. Don't change `returns`.

## Example

Two assets with variance 1 and correlation 0.8 have eigenvalues of 1.8 and 0.2. The weights are 0.707 and 0.707, and the share is 0.9.
