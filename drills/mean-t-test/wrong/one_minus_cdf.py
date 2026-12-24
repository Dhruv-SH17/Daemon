import math

import numpy as np


def mean_test(profits: np.ndarray) -> tuple[float, float, float, float]:
    """Returns (mean, standard error, t-statistic, p-value) for the hypothesis that the true mean is 0."""
    x = profits[~np.isnan(profits)]
    n = len(x)
    if n < 2:
        raise ValueError("needs 2 or more values")
    mean = float(x.mean())
    error = float(x.std(ddof=1)) / math.sqrt(n)
    t = mean / error
    return mean, error, t, 2 * (1 - (1 + math.erf(abs(t) / math.sqrt(2))) / 2)
