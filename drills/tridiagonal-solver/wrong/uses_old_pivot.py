def solve_tridiagonal(lower, diag, upper, rhs):
    n = len(diag)
    d, b = list(diag), list(rhs)
    for i in range(1, n):
        m = lower[i - 1] / diag[i - 1]
        d[i] = diag[i] - m * upper[i - 1]
        b[i] = rhs[i] - m * b[i - 1]
    x = [0.0] * n
    x[-1] = b[-1] / d[-1]
    for i in range(n - 2, -1, -1):
        x[i] = (b[i] - upper[i] * x[i + 1]) / d[i]
    return x
