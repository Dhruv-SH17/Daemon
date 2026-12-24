import numpy as np


def autocorrelations(x: np.ndarray, max_lag: int) -> np.ndarray:
    """The autocorrelation at lags 1 to max_lag."""
    if (x == x[0]).all():
        return np.full(max_lag, np.nan)
    d = x - x.mean()
    return np.array([d[k:] @ d[:-k] for k in range(1, max_lag + 1)]) / (d @ d)


def significant_lags(x: np.ndarray, max_lag: int) -> list[int]:
    """The lags whose autocorrelation is more than 2 / sqrt(n) from zero."""
    r = autocorrelations(x, max_lag)
    return (np.flatnonzero(np.abs(r) > 2 / np.sqrt(len(x))) + 1).tolist()
