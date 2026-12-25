import numpy as np


def main_factor(returns: np.ndarray) -> tuple[np.ndarray, float]:
    values, vectors = np.linalg.eigh(returns.T @ returns / (len(returns) - 1))
    weights = vectors[:, -1]
    if weights.sum() < 0:
        weights = -weights
    return weights, float(values[-1] / values.sum())
