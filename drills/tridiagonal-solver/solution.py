def solve_tridiagonal(lower: list[float], diag: list[float], upper: list[float], rhs: list[float]) -> list[float]:
    """Solves a tridiagonal system in O(n)."""
    n = len(diag)
    # Going down, equation i becomes x[i] + up[i] * x[i + 1] = x_part[i].
    up, x = [0.0] * n, [0.0] * n
    for i in range(n):
        below = lower[i - 1] if i else 0.0
        pivot = diag[i] - (below * up[i - 1] if i else 0.0)
        up[i] = upper[i] / pivot if i < n - 1 else 0.0
        x[i] = (rhs[i] - (below * x[i - 1] if i else 0.0)) / pivot
    for i in range(n - 2, -1, -1):
        x[i] -= up[i] * x[i + 1]
    return x
