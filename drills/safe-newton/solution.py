def solve(f, df, lo: float, hi: float) -> float:
    """A root of f between lo and hi. Raises ValueError if f has the same sign at both ends."""
    at_lo, at_hi = f(lo), f(hi)
    if at_lo == 0:
        return lo
    if at_hi == 0:
        return hi
    if (at_lo > 0) == (at_hi > 0):
        raise ValueError("f has the same sign at both ends")

    x, last_step = (lo + hi) / 2, hi - lo
    for _ in range(98):
        y = f(x)
        if y == 0:
            return x
        if (y > 0) == (at_lo > 0):
            lo = x
        else:
            hi = x
        slope = df(x)
        guess = x - y / slope if slope else lo
        # Bisect if Newton leaves the interval, or isn't at least halving its step.
        if not lo < guess < hi or abs(guess - x) > last_step / 2:
            guess = (lo + hi) / 2
        last_step = abs(guess - x)
        x = guess
        if last_step < 1e-12 * max(1.0, abs(x)):
            break
    return x
