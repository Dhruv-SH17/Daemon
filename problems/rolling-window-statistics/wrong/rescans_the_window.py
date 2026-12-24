import warnings

import numpy as np


def rolling_stats(x: np.ndarray, window: int, min_count: int) -> tuple[np.ndarray, np.ndarray]:
    """Right, but does n * window work."""
    window = min(window, max(len(x), 1))
    mean, variance = np.full(len(x), np.nan), np.full(len(x), np.nan)
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        for i in range(len(x)):
            w = x[max(0, i - window + 1):i + 1]
            n = np.count_nonzero(~np.isnan(w))
            if n >= min_count and n:
                mean[i] = np.nanmean(w)
                if n >= 2:
                    variance[i] = np.nanvar(w, ddof=1)
    return mean, variance
