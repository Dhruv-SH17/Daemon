def solve(f, df, lo: float, hi: float) -> float:
    a, b = f(lo), f(hi)
    if a == 0:
        return lo
    if b == 0:
        return hi
    if (a > 0) == (b > 0):
        raise ValueError("same sign")
    for _ in range(60):
        mid = (lo + hi) / 2
        if (f(mid) > 0) == (a > 0):
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2
