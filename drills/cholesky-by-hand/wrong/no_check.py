import numpy as np


def cholesky(a: np.ndarray) -> np.ndarray:
    n = len(a)
    low = np.zeros((n, n))
    for i in range(n):
        for j in range(i):
            low[i, j] = (a[i, j] - low[i, :j] @ low[j, :j]) / low[j, j]
        low[i, i] = np.sqrt(abs(a[i, i] - low[i, :i] @ low[i, :i]))
    return low
