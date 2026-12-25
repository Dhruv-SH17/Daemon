import math
import numpy as np


def put_prices(spots, strike, rate, vol, years, american):
    normal = np.vectorize(lambda x: 0.5 * math.erfc(-x / math.sqrt(2)))
    d = (np.log(spots / strike) + (rate + vol * vol / 2) * years) / (vol * math.sqrt(years))
    price = strike * math.exp(-rate * years) * normal(vol * math.sqrt(years) - d) - spots * normal(-d)
    return np.maximum(price, strike - spots) if american else price
