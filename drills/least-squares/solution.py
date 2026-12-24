from typing import NamedTuple

import numpy as np


class Fit(NamedTuple):
    coef: np.ndarray         # the intercept first, then one for each column of X
    std_error: np.ndarray    # in the same order
    t_stat: np.ndarray       # in the same order
    r_squared: float


def least_squares(X: np.ndarray, y: np.ndarray) -> Fit:
    """Regresses y on the columns of X and an intercept."""
    n, k = X.shape
    A = np.column_stack([np.ones(n), X])
    Q, R = np.linalg.qr(A)
    coef = np.linalg.solve(R, Q.T @ y)

    residual = y - A @ coef
    ssr = residual @ residual
    variance = ssr / (n - k - 1)
    R_inv = np.linalg.inv(R)
    std_error = np.sqrt(variance * (R_inv**2).sum(axis=1))  # A'A = R'R, so its inverse is R_inv R_inv'

    from_mean = y - y.mean()
    return Fit(coef, std_error, coef / std_error, float(1 - ssr / (from_mean @ from_mean)))
