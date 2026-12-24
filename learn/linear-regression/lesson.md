Regression answers "how much does this move when that moves?" It gives you hedge ratios, betas and most simple signals. It's also a favourite interview topic, because it's easy to use and easy to misunderstand.

You need covariance from [Variance and distributions](/learn/variance-and-distributions), and standard errors from [Estimation and testing](/learn/estimation-and-testing).

## One variable

You have pairs `(x, y)`, and want the line `a + b × x` that predicts `y` best. For each point, the **residual** is the actual `y` minus the predicted one. **Least squares** picks `a` and `b` to make the sum of squared residuals as small as possible. The answer is:

```
b = Cov(x, y) / Var(x)
a = mean(y) - b × mean(x)
```

The second line says that the fit always goes through the point of the two means.

*Example.* Take `x = -2, -1, 0, 1, 2` and `y = -3, -1, 1, 1, 4`. The mean of `x` is 0 and of `y` is 0.4. The sum of `x × y` is `6 + 1 + 0 + 1 + 8 = 16`, and the sum of `x²` is 10. So `b = 1.6` and `a = 0.4`. The residuals are -0.2, 0.2, 0.6, -1 and 0.4. They add up to 0, as they always do with an intercept.

As covariance is correlation times both SDs:

```
b = correlation × SD(y) / SD(x)
```

So beta mixes two things: how tightly the two are linked, and how large their moves are. If a stock's beta to the index is 1.2, it moves by 1.2% on average when the index moves by 1%. To hedge £1 million of the stock, you sell £1.2 million of the index. That's the same minimum-variance hedge as before. The risk that's left is `SD(y) × sqrt(1 - correlation²)`.

## R-squared

**R²** is the share of the variance of `y` that the line explains:

```
R² = 1 - (sum of squared residuals) / (sum of squared distances from the mean of y)
```

In the example, it's `1 - 1.6 / 27.2 = 0.94`. With one variable, R² is the square of the correlation.

**A tiny R² can be worth a lot.** Suppose that a signal predicts tomorrow's return with an R² of 0.1%, so the correlation is 0.032. If you size each daily bet by the forecast, the Sharpe ratio per bet is about 0.032, and over a year it's `0.032 × sqrt(252) = 0.5`. Do it on 100 independent bets a day, and it's 5, before costs. Real bets are never that independent, but the point holds. In return prediction, an R² of 10% almost certainly means a bug.

## Many variables

Put each variable in a column of a matrix `X`, with a column of ones for the intercept. Minimising the squared residuals gives the **normal equations**:

```
X'X b = X'y          so on paper, b = (X'X)⁻¹ X'y
```

`X'` is the transpose. Geometrically, the prediction is the point nearest to `y` among all combinations of the columns, so the residuals are at right angles to every column.

Each coefficient is the effect of its variable **with the others held fixed**. So a coefficient can change, or even change sign, when you add another variable.

**Don't compute the inverse.** How much a matrix can magnify rounding errors is its **condition number**, and forming `X'X` squares it. We made two columns that differ by about 1 part in 10 million, and a `y` with true coefficients of 1, 2 and 3:

| Method | Result |
|---|---|
| `np.linalg.inv(X.T @ X) @ X.T @ y` | 1.008, 1.971, 2.984 |
| `np.linalg.solve(X.T @ X, X.T @ y)` | 1.000, 1.682, 3.318 |
| `np.linalg.lstsq(X, y)` | 1.000, 2.000, 3.000 |

`lstsq` works on `X` directly. So does the **QR** method: write `X = QR`, where the columns of `Q` are at right angles with length 1, and `R` is upper triangular. Then solve `R b = Q'y`. Both cost O(nk²) for `n` rows and `k` columns.

## How sure are you?

The variance of the noise is estimated by `s²`: the sum of squared residuals over `n` minus the number of coefficients. Then:

```
variances of the coefficients = s² × the diagonal of (X'X)⁻¹
with one variable:  standard error of b = s / (SD(x) × sqrt(n))
```

Divide each coefficient by its standard error to get its t-statistic, and read it as in the last lesson. You learn more from more data, less noise, or an `x` that **varies more**. If `x` hardly moves, no amount of care will tell you its effect.

With 100,000 rows, that R² of 0.1% has a t-statistic of 10. A low R² and a certain effect go together perfectly well.

## What it assumes

1. The average error is 0 whatever the value of `x`. If not, the coefficients are **biased**. This is the one that matters most, and more data doesn't fix it.
2. The errors have the same variance, and aren't related to each other. If not, the coefficients are still fine, but the *standard errors* are wrong.
3. The errors are normal. This only matters for small samples.

`x` and `y` don't have to be normal. [Regression in practice](/learn/regression-in-practice) is about what to do when 1 and 2 fail.

## y on x, or x on y?

They're different lines. If both have an SD of 1 and a correlation of 0.8, the slope of `y` on `x` is 0.8. The slope of `x` on `y` is also 0.8, and **not** `1 / 0.8 = 1.25`. The product of the two slopes is always the correlation squared.

Each regression minimises errors in its own left-hand side. So regress the thing that you want to predict, or that you hold and want to hedge, on the other.

For the same reason, noise in `x` pulls the slope **towards zero**:

```
measured slope = true slope × Var(x) / (Var(x) + Var(noise in x))
```

## Common mistakes

- **Leaving out the intercept.** The line is forced through zero, and the slope bends to make up for it.
- **Judging a model by in-sample R².** It never falls when you add a column. With 250 rows and 10 columns of pure noise, it averages 4%.
- **Reading a slope as a cause.** Ice cream sales predict sunburn.
- **Regressing one price on another.** Use returns, for the reasons in [Time series basics](/learn/time-series-basics).

## In an interview

Be ready to derive the slope: set the derivative of the squared error to zero, and you get covariance over variance. Then explain how you'd compute it, and what could make it wrong. A good sentence is: "Beta is the correlation times the ratio of volatilities, so it can change because the link changed or just because one volatility did."
