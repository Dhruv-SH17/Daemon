A portfolio of 500 stocks has 500 weights and 124,750 pairs of stocks that can move together. Linear algebra is how you handle that in one line. Interviews don't ask for long proofs. They ask what a covariance matrix says, what an eigenvector means, and what goes wrong when you invert a matrix made from noisy data.

## Portfolios as vectors

Put the weights in a vector `w` and the expected returns in `m`. The portfolio's expected return is `w · m`, the sum of the products.

The **covariance matrix** `C` holds how each pair moves together. Entry `(i, j)` is the covariance of assets `i` and `j`, and the diagonal holds the variances. The portfolio's variance is

```
variance = wᵀ C w = sum over i and j of w[i] * w[j] * C[i, j]
```

Take two assets with volatilities of 20% and 30%, a correlation of 0.5 and equal weights:

```
C = | 0.04  0.03 |        0.5 * 0.2 * 0.3 = 0.03
    | 0.03  0.09 |

variance = 0.25 * (0.04 + 0.03 + 0.03 + 0.09) = 0.0475
volatility = 21.8%
```

That's below the average of the two, 25%. The gap is **diversification**, and it closes when the correlation is 1.

## What makes a covariance matrix valid

A variance can't be negative, so `wᵀ C w >= 0` for every `w`. A matrix like that is **positive semi-definite**. If it's always above 0 (except when `w` is all zeros), it's **positive definite**.

Correlations can't be chosen freely. If A and B have a correlation of 0.9, and so do B and C, then A and C can't have -0.9. The matrix would have an eigenvalue of -0.8, and some portfolio would have a negative variance. A favourite interview question asks for the range. With correlations `a` and `b`, the third lies between

```
a*b - sqrt((1 - a²)(1 - b²))   and   a*b + sqrt((1 - a²)(1 - b²))
```

For 0.9 and 0.9, that's from 0.62 to 1.

Invalid matrices turn up in practice when each correlation comes from different days, or when somebody edits one by hand for a stress test.

## Eigenvectors: the independent directions

An **eigenvector** of `C` is a direction that the matrix only stretches: `C v = λ v`. The stretch `λ` is its **eigenvalue**.

For a covariance matrix, they have a clear meaning. Each eigenvector is a portfolio, their returns are uncorrelated with each other, and each eigenvalue is that portfolio's variance (with squared weights adding up to 1).

For two assets with variance 1 and a correlation of 0.8:

| Eigenvector | Eigenvalue | Meaning |
|---|---|---|
| (0.71, 0.71) | 1.8 | Both move together |
| (0.71, -0.71) | 0.2 | One against the other |

The eigenvalues add up to the total variance, here 2. So "moving together" explains 90% of it.

This is **principal component analysis**, or PCA. In shares, the first component is roughly the market, and later ones are often sectors. In interest rates, three components explain nearly all the movement of the curve: its level, its slope and its curvature.

Uses: hedging the few directions that matter, cutting many correlated signals down to a few, and finding what's left once the market is taken out.

## Cholesky: a square root for matrices

If `C` is positive definite, it can be written as `C = L Lᵀ`, with `L` lower triangular. To simulate correlated returns, draw independent normals `z` and take `L z`:

```
L = | 1.0  0.0 |      first  = z1
    | 0.8  0.6 |      second = 0.8 * z1 + 0.6 * z2
```

You should be able to produce that second line from memory: `ρ z1 + sqrt(1 - ρ²) z2` has variance 1 and correlation ρ with `z1`.

The factorisation fails if the matrix isn't positive definite, which makes it the usual quick test.

## Solving, not inverting

Many formulas contain an inverse. The best weights for return against risk are proportional to `C⁻¹ m`, and least squares is `(XᵀX)⁻¹ Xᵀy`. In code, **solve the system** instead of computing the inverse. It's faster and more accurate:

```python
w = np.linalg.solve(C, m)          # not np.linalg.inv(C) @ m
```

The real danger is a matrix that's **nearly singular**: some portfolio has almost no variance. The inverse divides by that tiny eigenvalue, and small errors in the data become huge weights. The **condition number**, the largest eigenvalue over the smallest, measures this. As a rule of thumb, you lose as many digits as it has zeros.

## Noise in large matrices

With 100 assets that are truly independent, and 250 days of data, every true eigenvalue is 1. The measured ones run from about 0.14 to 2.6. The largest looks like a factor, and the smallest looks like an almost riskless portfolio. Neither is real.

An optimiser puts its largest bets on exactly those false riskless portfolios. With fewer days than assets, some eigenvalues are 0 and `C` can't be inverted at all. The usual fixes:

- **Shrinkage:** mix `C` with something simple, such as its own diagonal.
- **A factor model:** a few common factors, plus separate noise for each asset.
- **Limits** on the weights.

## Common mistakes

- **Using correlation where the formula needs covariance.** `C[i, j] = ρ * σi * σj`.
- **Reading eigenvectors by row.** NumPy returns them in columns.
- **Trusting an eigenvector's sign.** It's arbitrary, and can flip from day to day.
- **Averaging volatilities** to get a portfolio's. Only variances and covariances add up.

## In an interview

Give the meaning before the algebra: "The first eigenvector is the portfolio with the most variance, and its eigenvalue is that variance." If someone suggests putting a sample covariance matrix into an optimiser, ask how many days and how many assets there are. That question shows more than knowing the formula.
