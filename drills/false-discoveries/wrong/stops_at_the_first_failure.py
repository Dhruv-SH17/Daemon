import numpy as np


def discoveries(p_values: np.ndarray, q: float) -> np.ndarray:
    keep = np.zeros(len(p_values), dtype=bool)
    m = int((~np.isnan(p_values)).sum())
    for rank, i in enumerate(np.argsort(p_values)[:m], 1):
        if p_values[i] > q * rank / m:
            break
        keep[i] = True
    return keep
