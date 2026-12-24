import numpy as np


def fill_forward(x: np.ndarray, limit: int) -> np.ndarray:
    """Replaces NaN with the last value before it, if that's at most `limit` positions back."""
    if len(x) == 0:
        return x.copy()
    position = np.arange(len(x))
    # The position of the last value so far. Before the first one it's 0, where x is NaN anyway.
    last = np.maximum.accumulate(np.where(np.isnan(x), 0, position))
    return np.where(position - last <= limit, x[last], np.nan)
