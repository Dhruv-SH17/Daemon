Most statistics assumes that your samples are independent, and come from a distribution that doesn't change. Prices break both assumptions. If you ignore that, you'll find strong relationships that don't exist.

You need [Variance and distributions](/learn/variance-and-distributions) and [Linear regression](/learn/linear-regression). [Random walks and Markov chains](/learn/random-walks-and-markov-chains) helps too.

## Prices and returns

A **simple return** is `P[t] / P[t-1] - 1`. A **log return** is `ln(P[t] / P[t-1])`. They're almost equal for small moves.

- Log returns add up **over time**. A rise of 10% and then a fall of 10% leaves you at `1.1 × 0.9 = 0.99`. The simple returns add up to 0. The log returns are 0.0953 and -0.1054, which add up to -0.0101, and that's `ln(0.99)`.
- Simple returns add up **across a portfolio**. If half your money earns 4% and half earns 2%, you earn 3%. That isn't exact for log returns.

## Stationary or not?

A series is **stationary** if its behaviour doesn't depend on when you look: the same mean, the same variance, and the same links between neighbours. Then an average over the past tells you something about the future.

A **random walk** is `x[t] = x[t-1] + noise`. It isn't stationary. Its variance grows with every step, and it has no level to return to. Prices are close to random walks. Their returns are much closer to stationary, so model the returns.

## Autocorrelation

The **autocorrelation** at lag `k` is the correlation of a series with itself, `k` steps earlier. If it's positive at lag 1, moves tend to continue. If it's negative, they tend to reverse.

On pure noise, an estimate from `n` points has a standard error of about `1 / sqrt(n)`. So the usual band is `±2 / sqrt(n)`: with 400 returns, it's ±0.10. About one lag in twenty falls outside by luck, so look at 20 lags and you should expect a false alarm.

## Mean reversion and the half-life

The simplest model between noise and a random walk is the **AR(1)**, where "AR" stands for autoregressive:

```text
x[t+1] - m = phi × (x[t] - m) + noise
```

With `phi = 0`, it's noise around `m`. With `phi = 1`, it's a random walk. In between, it's pulled back, and the expected distance from `m` is multiplied by `phi` at each step. The **half-life** is the time for that distance to halve:

```text
half-life = ln(0.5) / ln(phi)      phi = 0.9 gives 6.6 steps, and 0.99 gives 69
```

You find `phi` by regressing each value on the one before. But be careful: the estimate is biased downwards. We fitted an AR(1) to 20,000 random walks of 250 steps. 96% had a `phi` below 1, and the typical "half-life" was 40 steps. None of them reverted to anything.

The usual t-test doesn't save you either, because its bell curve doesn't apply to a random walk. The **Dickey-Fuller test** uses the same t-statistic, for `phi - 1`, with stricter limits. For a 5% test with an intercept, it must be below about -2.9, not -1.65. In our simulation, 29% of random walks had a t-statistic below -2.

## Volatility comes in clusters

Returns themselves have almost no autocorrelation, but their **squares** do. A wild day tends to be followed by another. So yesterday's volatility says a lot about today's.

The simplest estimate that uses this is an exponentially weighted moving average, or **EWMA**:

```text
variance[t+1] = lambda × variance[t] + (1 - lambda) × return[t]²
```

A common choice for daily data is `lambda = 0.94`, where a day's weight halves every 11 days. If volatility is 1% and the stock moves 3%, the new variance is `0.94 × 1 + 0.06 × 9 = 1.48`, so volatility rises to 1.22%. The estimate for tomorrow uses returns up to today, and no later. The problem [Volatility from irregular prices](/problems/irregular-volatility) does it for ticks.

## Scaling by the square root of time

If returns are uncorrelated, variances add, so a daily volatility of 1% is `1% × sqrt(252) = 15.9%` a year. It doesn't need a normal distribution, or a constant volatility if you want the average. It does need **no autocorrelation**. For two days, with a lag 1 autocorrelation of `r`:

```text
variance of 2 days = 2 × (1 + r) × daily variance
```

For `h` days, add `2 × (h - k) × r[k]` for each lag `k`. Reversal makes long-run volatility lower than the rule says, and trends make it higher.

## The bounce between bid and ask

Trades happen at the bid or at the ask. Suppose that the mid never moves, and buyers and sellers arrive at random. The trade price still jumps up and down by the spread, and its changes have a lag 1 autocorrelation of -0.5. If the mid moves too, with a variance of `v` per trade, and the spread is `s`:

```text
autocorrelation at lag 1 = -(s²/4) / (s²/2 + v)
```

It looks like mean reversion, but you can't trade it, since you'd pay the spread to try. So use mid prices for short horizons.

## Two prices that look connected

Take two random walks with nothing in common, and regress one on the other. With 250 steps, 85% of pairs had a slope with a t-statistic beyond ±2, and one pair in six had an R² above 0.5. This is **spurious regression**. More data makes it worse: with 1,000 steps, it was 93%. When we used the *changes* instead, 5% were significant, as they should be.

Sometimes two prices really are tied together, such as two share classes of one company. Each wanders, but some combination of them, `y - b × x`, is stationary. They're **cointegrated**, and that's the basis of **pairs trading**: buy the spread when it's low and sell it when it's high. Correlation of returns is another thing: two stocks can move together every day and still drift apart for ever.

To test for it, regress `y` on `x`, then test the residuals for mean reversion. The regression has already chosen `b` to make the residuals look stable, so the limit is stricter still: about -3.4. If you searched thousands of pairs, read [Overfitting and validation](/learn/overfitting-and-validation) next.

## Common mistakes

- **Correlating price levels.** Use returns, or test for cointegration.
- **Treating a half-life as evidence.** Every random walk gives you one.
- **Scaling the volatility of 1-second trade prices up to a year.** The bounce makes it far too high.
- **Regressing overlapping returns with ordinary standard errors.** [Regression in practice](/learn/regression-in-practice) has the fix.

## In an interview

You may be shown a chart of two prices and asked if they're related. Say what you'd compute, in order: returns, their correlation, then a cointegration test on the levels. A good sentence is: "Both series trend, so a high R² on the levels means nothing. I'd check whether the residual is stationary, and whether its half-life is short enough to pay the costs."
