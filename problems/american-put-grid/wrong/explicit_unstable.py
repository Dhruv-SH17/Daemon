import numpy as np


def put_prices(spots, strike, rate, vol, years, american):
    width = max(5 * vol * np.sqrt(years) + 0.1, 0.8)
    x = np.linspace(-width, width, 601)
    s = strike * np.exp(x)
    payoff = np.maximum(strike - s, 0.0)
    dx, dt = x[1] - x[0], years / 1000
    a, b = vol * vol / 2 / dx**2, (rate - vol * vol / 2) / (2 * dx)
    v = payoff.copy()
    with np.errstate(all="ignore"):
        for k in range(1, 1001):
            new = v.copy()
            new[1:-1] = v[1:-1] + dt * ((a - b) * v[:-2] - (2 * a + rate) * v[1:-1] + (a + b) * v[2:])
            new[0] = strike * (1.0 if american else np.exp(-rate * k * dt)) - s[0]
            v = np.maximum(new, payoff) if american else new
    return np.interp(np.log(np.asarray(spots) / strike), x, v)
