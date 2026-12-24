import numpy as np


def sharpe_interval(returns: np.ndarray, starts: np.ndarray, block: int, level: float) -> tuple[float, float]:
    """A confidence interval for the yearly Sharpe ratio, from resampled blocks of days."""
    n = len(returns)
    days = np.minimum(starts[:, :, None] + np.arange(block), n - 1)
    days = days.reshape(len(starts), -1)[:, :n]
    resamples = returns[days]
    sharpe = resamples.mean(axis=1) / resamples.std(axis=1, ddof=1) * np.sqrt(252)
    low, high = np.quantile(sharpe, [(1 - level) / 2, (1 + level) / 2])
    return float(low), float(high)
