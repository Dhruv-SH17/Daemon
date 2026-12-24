import numpy as np


def rolling_stats(x: np.ndarray, window: int, min_count: int) -> tuple[np.ndarray, np.ndarray]:
    """The mean and sample variance of the last `window` values at each position, leaving out NaN."""
    raise NotImplementedError  # TODO
