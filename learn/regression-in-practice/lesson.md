Market data breaks every assumption of the textbook regression: variables move together, volatility changes, errors are linked over time, and some prices are simply wrong. Interviewers know this. They ask "what happens to the regression if...", and this lesson covers the usual endings.

It follows on from [Linear regression](/learn/linear-regression). The figures come from simulations in NumPy.

## Columns that move together

If two variables are highly correlated, regression can't tell which one deserves the credit. This is **collinearity**. We simulated `y = x1 + x2 + noise` on 250 rows:

| Correlation of x1 and x2 | Spread (SD) of each coefficient | Spread of their sum |
|---|---|---|
| 0 | 0.32 | 0.45 |
| 0.95 | 0.99 | 0.32 |

Each coefficient is three times less certain, and often has the wrong sign. But their sum, which decides the predictions, is fine. So collinearity ruins the *explanation*, not the forecast, as long as the two keep moving together.

A coefficient's standard error is multiplied by `1 / sqrt(1 - R²)`, where this R² comes from regressing that column on the others. The square of that factor is the **variance inflation factor**. For a correlation of 0.95 it's 10. You can drop a column, combine the two, or shrink the coefficients with ridge.

## A variable that's missing

Suppose that `y = b1 × x1 + b2 × x2 + noise`, but you leave out `x2`. Then `x1` takes the credit for whatever it shares with `x2`:

```
slope you get for x1 = b1 + b2 × (slope of x2 on x1)
```

This is **omitted variable bias**. More data doesn't remove it. The usual case: your clever signal is really just exposure to the market. Put the market in the regression, and see what's left.

## Standard errors that lie

**Changing volatility.** If the size of the errors depends on `x` or on time, they're **heteroskedastic**. The coefficients are still unbiased, but the ordinary standard errors are wrong. In a test with noise proportional to `|x|`, a useless signal was "significant" at 5% in 26% of runs. **Robust** errors, due to White, use each point's own squared residual. They brought it down to 6%.

**Errors linked over time.** The most common cause is one you create yourself. To predict 20-day returns, you take one every day. Neighbouring rows then share 19 of their 20 days, so 1,000 rows hold only about 50 separate periods. We regressed such returns on a slow-moving signal with no predictive power:

| Standard errors | "Significant" at 5% |
|---|---|
| Ordinary | 60% |
| **Newey-West**, 19 lags | 11% |
| Ordinary, on every 20th row only | 5% |

Newey-West adds the products of nearby errors to White's estimate, with weights that fall as they get further apart. Use at least as many lags as the overlap. It's a great improvement, but not perfect, so check against non-overlapping data.

## One bad tick

Squaring makes large errors count most. A point's **leverage** depends on how far its `x` is from the average. A point with high leverage pulls the line towards itself.

Take 100 points exactly on the line `y = x`, where `x` has a mean of 0 and an SD of 1. Add one bad point at `(10, -10)`. The slope falls from 1 to 0.005. One row in 101 has wiped out a perfect relationship.

So plot the data first. Fix or remove values that are wrong. Clip values that are real but extreme, with limits that you chose without looking at the result. Or use a loss that grows more slowly than the square, such as Huber's.

## Scaling and shrinking

Multiply a column by 100 and its coefficient is divided by 100. The t-statistic, the R² and the predictions don't change. Add a constant to a column, and only the intercept moves.

That stops being true once you penalise large coefficients:

- **Ridge** adds `lambda × (sum of b²)` to the squared error. The solution is `(X'X + lambda × I)⁻¹ X'y`. It shrinks everything, and shares the credit between similar columns.
- **Lasso** adds `lambda × (sum of |b|)`. It sets some coefficients to exactly 0, so it also selects variables. Among similar columns, it tends to pick one, almost at random.

With one centred variable, ridge is easy to see: the slope is `Sxy / (Sxx + lambda)`, where `Sxy` and `Sxx` are the sums of products of distances from the means.

Both are **biased on purpose**: a little bias for much less variance. For the two columns with correlation 0.95, `lambda = 50` moved the average coefficient from 1 to 0.91, but cut its typical error from 1.0 to 0.26.

Before you fit, scale each column to an SD of 1, because the penalty treats all coefficients alike. **Don't penalise the intercept**: centre `X` and `y` first, then put it back. Choose `lambda` on later data, not on the data you fit. [Overfitting and validation](/learn/overfitting-and-validation) shows how.

## Prices against prices

Regress one random walk on another, unrelated one, and you'll usually get a large t-statistic. In our runs with 1,000 steps, more than 90% were beyond ±2. This is **spurious regression**. Use returns, unless you have a reason to believe that the levels are tied together. [Time series basics](/learn/time-series-basics) covers both cases.

## Keeping it up to date

Hedge ratios drift, so you refit on a recent window. Refitting from scratch costs O(window) for each tick. But the slope only needs two means and two sums:

```
Sxx = sum of (x - mean x)²
Sxy = sum of (x - mean x)(y - mean y)
b   = Sxy / Sxx
```

You can add a new point to these, and remove the oldest, in O(1). Don't use raw sums of `x²`. With prices near 50,000, you'd subtract two huge numbers to find a small one. Since rounding builds up, and a bad tick leaves its error behind, recompute from scratch now and then.

A short window follows changes quickly but is noisy. A long one is steady but late.

## Quick questions

| What if you... | Coefficients | t-statistics |
|---|---|---|
| Duplicate every row | Same | Up by about `sqrt(2)`, and wrong |
| Duplicate a column | Not unique: only the sum is fixed | Undefined, as `X'X` can't be inverted |
| Multiply `y` by 10 | 10 times larger | Same |
| Add 5 to `x` | Only the intercept changes | Same for the slope |
| Swap `x` and `y` | A different line, not the inverse | Same for the slope, with one variable |

The first row is the idea behind this whole lesson: copied rows add no information, but the formula doesn't know that. Overlapping returns are the same mistake in disguise.

## Common mistakes

- **Dropping a variable because its t-statistic is low, when a similar one is also in the model.** Together they may matter a lot.
- **Treating robust errors as a cure for bias.** They fix the uncertainty, not the coefficient.
- **Removing outliers until the result looks good.** Set the rule first.
- **Scaling with the mean and SD of the whole sample.** That uses the future. See [Backtesting mistakes](/learn/backtesting-mistakes).

## In an interview

For "what happens if", split your answer in three: the coefficients, their standard errors, and the predictions. They often behave differently. A good sentence is: "Duplicating the data leaves the coefficients alone, but the t-statistics rise by about root two, because the formula thinks I have twice the evidence."
