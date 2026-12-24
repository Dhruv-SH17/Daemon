import numpy as np


def sharpe_interval(returns: np.ndarray, starts: np.ndarray, block: int, level: float) -> tuple[float, float]:
    """A confidence interval for the yearly Sharpe ratio, from resampled blocks of days."""
    raise NotImplementedError  # TODO
