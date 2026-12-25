def solve(f, df, lo: float, hi: float) -> float:
    if f(lo) == 0:
        return lo
    if f(hi) == 0:
        return hi
    if (f(lo) > 0) == (f(hi) > 0):
        raise ValueError("same sign")
    x = (lo + hi) / 2
    for _ in range(50):
        slope = df(x)
        if slope == 0:
            break
        x -= f(x) / slope
    return x
