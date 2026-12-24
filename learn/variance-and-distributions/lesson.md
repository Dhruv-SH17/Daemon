The average tells you what a bet is worth. The variance tells you how rough the ride will be, and so how big the bet can be. This lesson covers how risk adds up, and the handful of distributions that turn up again and again. It builds on [Expected value](/learn/expected-value).

## Variance

The variance is the average **squared** distance from the mean. The standard deviation, or SD, is its square root, which puts it back in the original units:

```
Var(X) = E[(X - mean)²] = E[X²] - (E[X])²
```

The second form is quicker by hand. For a fair die, `E[X²] = 91/6` and the mean is 3.5, so `Var = 15.17 - 12.25 = 2.92` and the SD is 1.71.

Scaling by `a` multiplies the SD by `a` and the variance by `a²`. Adding a constant changes neither.

## Adding risks

**Independent variances add. Standard deviations don't.**

One die has variance 2.92, so 100 dice have variance 292 and an SD of 17.1. The mean grew 100 times, but the SD grew only 10 times. In general, the SD of a sum of `n` independent, similar things grows with `sqrt(n)`.

This one fact explains a lot:

- **Volatility over time.** If daily moves have an SD of 1% and are independent, a 252-day trading year has `1% × sqrt(252) = 15.9%`. The number to remember is 16, which is `sqrt(256)`.
- **Averages.** The SD of an average of `n` samples is `SD / sqrt(n)`. To halve the error of a simulation, you need four times the samples. You'll use this in [Monte Carlo pricing](/problems/monte-carlo).
- **Many small edges.** Over `n` bets, profit grows with `n` and risk with `sqrt(n)`. A tiny edge repeated often becomes dependable.

## Covariance and correlation

If X and Y aren't independent, there's another term:

```
Var(X + Y) = Var(X) + Var(Y) + 2 × Cov(X, Y)
Var(X - Y) = Var(X) + Var(Y) - 2 × Cov(X, Y)
Cov(X, Y)  = E[XY] - E[X] × E[Y] = correlation × SD(X) × SD(Y)
```

Correlation runs from -1 to 1. Take two assets with SDs of 2 and 5 and a correlation of 0.6. The covariance is 6. Holding both has variance `4 + 25 + 12 = 41`. Holding one against the other has `4 + 25 - 12 = 17`. This is hedging.

How much Y should you sell to hedge one unit of X? Minimise `Var(X - hY)`, which is a quadratic in `h`, lowest at:

```
h = Cov(X, Y) / Var(Y) = correlation × SD(X) / SD(Y)
```

Zero correlation doesn't mean independent. If X is -1, 0 or 1 at random and `Y = X²`, the correlation is 0, but X decides Y completely.

## The distributions to know

| Name | What it counts | Mean | Variance |
|---|---|---|---|
| Binomial (n, p) | Successes in n independent tries | np | np(1 - p) |
| Geometric (p) | Tries until the first success | 1/p | (1 - p)/p² |
| Poisson (m) | Rare events in a fixed period | m | m |
| Exponential (rate r) | Time until the next event | 1/r | 1/r² |
| Uniform (0, 1) | A random point | 1/2 | 1/12 |
| Normal | Sums of many small things | any | any |

**Binomial.** `P(exactly k) = C(n, k) × p^k × (1 - p)^(n - k)`.

**Poisson.** `P(exactly k) = e^(-m) × m^k / k!`. It's what the binomial becomes when `n` is large and `p` is small, with `m = np`. If a feed drops 3 packets an hour on average, the chance of an hour with none is `e^-3 = 5%`.

**Exponential.** `P(wait > t) = e^(-rt)`. It has **no memory**: if you've already waited 10 seconds, the remaining wait has the same distribution as at the start. With two independent sources, the rates add, so the first event from either arrives at rate `r1 + r2`.

**Uniform.** The highest of `n` independent uniform points averages `n/(n + 1)`, and the lowest `1/(n + 1)`. The points cut the line into `n + 1` gaps that are equal on average, just like the aces in the deck.

## The normal approximation

The **central limit theorem** says that a sum of many independent, similar pieces is close to a normal distribution, whatever the pieces look like. So to estimate a probability for a sum, find how many SDs away you are, `z = (value - mean) / SD`, and use these figures:

| Distance from the mean | Chance of being within | Chance of being above |
|---|---|---|
| 1 SD | 68% | 16% |
| 1.645 SD | 90% | 5% |
| 2 SD | 95.4% | 2.3% |
| 3 SD | 99.7% | 0.13% |

*Example.* What's the chance of 540 or more heads in 1,000 flips? The mean is 500 and the SD is `sqrt(1000 × 0.25) = 15.8`. For whole-number counts, move halfway to the next value, because the bar for 540 starts at 539.5. This is the **continuity correction**. So `z = 39.5 / 15.8 = 2.5`, and the chance is about 0.6%.

Real market returns have **fat tails**: big moves happen far more often than a normal distribution predicts. Use it for the middle, and be careful with the ends.

## Common mistakes

- **Adding standard deviations.** Two independent risks of 3 and 4 make 5, not 7.
- **Subtracting variances for a difference.** `Var(X - Y)` still adds the two variances if they're independent.
- **Confusing `X + X` with two separate dice.** `2X` has variance `4 × Var(X)`. The sum of two independent rolls has only `2 × Var(X)`.
- **Computing a variance in code as `E[X²] - (E[X])²`.** It's fine on paper, but it loses precision with doubles. [Running statistics](/problems/running-stats) shows the stable method.

## In an interview

Give the mean and the SD first, before any exact probability. Then say how many SDs away the question is. A good sentence is: "The total has mean 350 and SD 17, so 400 is almost 3 SDs up, or roughly a 1 in 500 chance." State what you assumed, which is usually independence.
