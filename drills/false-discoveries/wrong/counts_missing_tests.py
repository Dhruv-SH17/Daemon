import numpy as np


def discoveries(p_values: np.ndarray, q: float) -> np.ndarray:
    ranked = np.sort(p_values)
    m = len(ranked)
    passing = np.flatnonzero(ranked <= q * np.arange(1, m + 1) / max(m, 1))
    if len(passing) == 0:
        return np.zeros(m, dtype=bool)
    return p_values <= ranked[passing[-1]]
