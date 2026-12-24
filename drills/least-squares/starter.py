from typing import NamedTuple

import numpy as np


class Fit(NamedTuple):
    coef: np.ndarray         # the intercept first, then one for each column of X
    std_error: np.ndarray    # in the same order
    t_stat: np.ndarray       # in the same order
    r_squared: float


def least_squares(X: np.ndarray, y: np.ndarray) -> Fit:
    """Regresses y on the columns of X and an intercept."""
    raise NotImplementedError  # TODO
