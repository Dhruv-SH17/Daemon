import numpy as np


def cholesky(a: np.ndarray) -> np.ndarray:
    n = len(a)
    low = np.zeros((n, n))
    for i in range(n):
        for j in range(i):
            low[i, j] = a[i, j] / low[j, j]
        left = a[i, i] - low[i, :i] @ low[i, :i]
        if left <= 1e-10:
            raise ValueError("not positive definite")
        low[i, i] = np.sqrt(left)
    return low
