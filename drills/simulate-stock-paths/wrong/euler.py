import numpy as np


def stock_paths(spot, drift, vol, years, normals):
    dt = years / normals.shape[1]
    growth = np.cumprod(1 + drift * dt + vol * np.sqrt(dt) * normals, axis=1)
    return spot * np.hstack([np.ones((len(normals), 1)), growth])
