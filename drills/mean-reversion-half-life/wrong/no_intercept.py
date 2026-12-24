import math
from typing import NamedTuple

import numpy as np


class Fit(NamedTuple):
    phi: float
    mean: float
    half_life: float


def fit_ar1(x: np.ndarray) -> Fit:
    before, after = x[:-1], x[1:]
    if len(x) < 3 or (before == before[0]).all():
        return Fit(math.nan, math.nan, math.nan)
    phi = float(before @ after / (before @ before))
    if phi >= 1:
        return Fit(phi, math.nan, math.inf)
    return Fit(phi, float(x.mean()), math.log(0.5) / math.log(phi) if phi > 0 else 0.0)
