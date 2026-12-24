import numpy as np


def _rolling_sum(x: np.ndarray, window: int) -> np.ndarray:
    """The sum of the last `window` values at each position."""
    total = np.concatenate(([0], np.cumsum(x)))
    end = np.arange(1, len(x) + 1)
    return total[end] - total[np.maximum(end - window, 0)]


def rolling_stats(x: np.ndarray, window: int, min_count: int) -> tuple[np.ndarray, np.ndarray]:
    """The mean and sample variance of the last `window` values at each position, leaving out NaN."""
    present = ~np.isnan(x)
    if not present.any():
        return np.full(len(x), np.nan), np.full(len(x), np.nan)

    # Work with distances from a typical value, so that the squares stay small.
    centre = x[present].mean()
    d = np.where(present, x - centre, 0.0)
    n = _rolling_sum(np.ones(len(x), np.int64), window)
    s = _rolling_sum(d, window)
    squares = _rolling_sum(d * d, window)

    with np.errstate(divide="ignore", invalid="ignore"):
        mean = centre + s / n
        variance = np.maximum((squares - s * s / n) / (n - 1), 0.0)
    enough = n >= min_count
    return np.where(enough, mean, np.nan), np.where(enough & (n >= 2), variance, np.nan)
