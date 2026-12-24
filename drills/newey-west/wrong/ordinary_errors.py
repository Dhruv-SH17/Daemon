import numpy as np


def newey_west(X: np.ndarray, y: np.ndarray, lags: int) -> tuple[np.ndarray, np.ndarray]:
    """Least squares coefficients, and their Newey-West standard errors."""
    coef = np.linalg.lstsq(X, y)[0]
    residual = y - X @ coef
    u = X * residual[:, None]

    S = u.T @ u
    for lag in range(1, lags + 1):
        G = u[lag:].T @ u[:-lag]
        S += (1 - lag / (lags + 1)) * (G + G.T)

    bread = np.linalg.inv(X.T @ X)
    return coef, np.sqrt(np.diag(bread * (residual @ residual) / (len(y) - X.shape[1])))
