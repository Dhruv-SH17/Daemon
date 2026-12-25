import numpy as np


def stock_paths(spot, drift, vol, years, normals):
    dt = years / normals.shape[1]
    logs = np.cumsum(drift * dt + vol * np.sqrt(dt) * normals, axis=1)
    return spot * np.exp(np.hstack([np.zeros((len(normals), 1)), logs]))
