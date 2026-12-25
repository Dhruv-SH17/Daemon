import numpy as np

SPACE, TIME = 600, 1000  # intervals


def put_prices(spots: np.ndarray, strike: float, rate: float, vol: float, years: float, american: bool) -> np.ndarray:
    """Prices puts for every spot with one finite difference grid."""
    # Wide enough for every spot, and for five standard deviations of movement beyond the strike.
    width = 5 * vol * np.sqrt(years) + 0.1
    offsets = np.linspace(-max(width, 0.8), max(width, 0.5), SPACE + 1)
    prices = strike * np.exp(offsets)
    payoff = np.maximum(strike - prices, 0.0)
    dx, dt = offsets[1] - offsets[0], years / TIME

    # Implicit step: (I - dt * A) new = old, with the values at both ends known.
    spread, drift = vol * vol / 2 / dx**2, (rate - vol * vol / 2) / (2 * dx)
    n = SPACE + 1
    step = np.eye(n)
    inner = np.arange(1, n - 1)
    step[inner, inner - 1] = -dt * (spread - drift)
    step[inner, inner] = 1 + dt * (2 * spread + rate)
    step[inner, inner + 1] = -dt * (spread + drift)
    back = np.linalg.inv(step)  # the same for every step, and small enough to keep

    values = payoff.copy()
    for k in range(1, TIME + 1):
        values[0] = strike * (1.0 if american else np.exp(-rate * k * dt)) - prices[0]
        values[-1] = 0.0
        values = back @ values
        if american:
            np.maximum(values, payoff, out=values)
    return np.interp(np.log(np.asarray(spots, dtype=float) / strike), offsets, values)
