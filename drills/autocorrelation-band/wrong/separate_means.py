import numpy as np


def autocorrelations(x: np.ndarray, max_lag: int) -> np.ndarray:
    if (x == x[0]).all():
        return np.full(max_lag, np.nan)
    return np.array([np.corrcoef(x[k:], x[:-k])[0, 1] for k in range(1, max_lag + 1)])


def significant_lags(x: np.ndarray, max_lag: int) -> list[int]:
    r = autocorrelations(x, max_lag)
    return (np.flatnonzero(np.abs(r) > 2 / np.sqrt(len(x))) + 1).tolist()
