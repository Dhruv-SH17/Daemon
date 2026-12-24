import math
from typing import NamedTuple

import numpy as np


class Fit(NamedTuple):
    phi: float
    mean: float
    half_life: float


def fit_ar1(x: np.ndarray) -> Fit:
    """Fits x[t+1] = c + phi * x[t] by least squares."""
    before, after = x[:-1], x[1:]
    if len(x) < 3 or (before == before[0]).all():
        return Fit(math.nan, math.nan, math.nan)
    mb, ma = before.mean(), after.mean()
    d = before - mb
    phi = float(d @ (after - ma) / (d @ d))
    if phi >= 1:
        return Fit(phi, math.nan, math.inf)
    # The line passes through (mb, ma), and the mean is where it crosses after = before.
    mean = float(mb + (ma - mb) / (1 - phi))
    return Fit(phi, mean, math.log(0.5) / math.log(phi) if phi > 0 else 0.0)
