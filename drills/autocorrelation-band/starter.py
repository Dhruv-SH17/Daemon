import numpy as np


def autocorrelations(x: np.ndarray, max_lag: int) -> np.ndarray:
    """The autocorrelation at lags 1 to max_lag."""
    raise NotImplementedError  # TODO


def significant_lags(x: np.ndarray, max_lag: int) -> list[int]:
    """The lags whose autocorrelation is more than 2 / sqrt(n) from zero."""
    raise NotImplementedError  # TODO
