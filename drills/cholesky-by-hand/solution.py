import numpy as np


def cholesky(a: np.ndarray) -> np.ndarray:
    """The lower triangular L with L @ L.T == a. Raises ValueError if `a` isn't positive definite."""
    n = len(a)
    low = np.zeros((n, n))
    for i in range(n):
        for j in range(i):
            low[i, j] = (a[i, j] - low[i, :j] @ low[j, :j]) / low[j, j]
        left = a[i, i] - low[i, :i] @ low[i, :i]
        if left <= 1e-10:
            raise ValueError("the matrix isn't positive definite")
        low[i, i] = np.sqrt(left)
    return low
