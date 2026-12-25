import numpy as np


def put_prices(spots, strike, rate, vol, years, american):
    width = max(5 * vol * np.sqrt(years) + 0.1, 0.8)
    x = np.linspace(-width, width, 601)
    s = strike * np.exp(x)
    payoff = np.maximum(strike - s, 0.0)
    dx, dt, n = x[1] - x[0], years / 1000, 601
    a, b = vol * vol / 2 / dx**2, rate / (2 * dx)
    m, i = np.eye(n), np.arange(1, n - 1)
    m[i, i - 1], m[i, i], m[i, i + 1] = -dt * (a - b), 1 + dt * (2 * a + rate), -dt * (a + b)
    back, v = np.linalg.inv(m), payoff.copy()
    for k in range(1, 1001):
        v[0], v[-1] = strike * (1.0 if american else np.exp(-rate * k * dt)) - s[0], 0.0
        v = back @ v
        if american:
            v = np.maximum(v, payoff)
    return np.interp(np.log(np.asarray(spots) / strike), x, v)
