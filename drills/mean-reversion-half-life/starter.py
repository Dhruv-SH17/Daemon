from typing import NamedTuple

import numpy as np


class Fit(NamedTuple):
    phi: float
    mean: float
    half_life: float


def fit_ar1(x: np.ndarray) -> Fit:
    """Fits x[t+1] = c + phi * x[t] by least squares."""
    raise NotImplementedError  # TODO
