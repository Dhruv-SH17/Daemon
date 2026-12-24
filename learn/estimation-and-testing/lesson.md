Every backtest gives you an average, and every average is partly luck. The skill is to say how much. This lesson gives you the standard error, the t-statistic, and a quick answer to "how many years of data do we need?"

It builds on [Variance and distributions](/learn/variance-and-distributions), mainly the fact that independent variances add. The simulated figures come from thousands of runs in NumPy.

## An average is an estimate

A strategy has some true average profit per day, which you never see. You see the average of a sample. Another sample would have given another average.

If the days are independent with standard deviation `sd`, the average of `n` of them has its own standard deviation, called the **standard error**:

```
standard error = sd / sqrt(n)
```

You don't know `sd` either, so estimate it from the same sample, dividing by `n - 1`. The distances are measured from the sample's own mean, which sits a little too close to the data, and `n - 1` makes up for it.

*Example.* Over 252 days, a strategy made 5 basis points a day on average, with an SD of 100. A basis point, or bp, is 0.01%. The standard error is `100 / sqrt(252) = 6.3` bp.

## Confidence intervals

For large `n`, the average is close to normal, by the central limit theorem. So this range catches the true value in about 95% of samples:

```
average ± 1.96 × standard error
```

Here that's 5 ± 12.3, or from -7.3 to 17.3 bp a day. The strategy may be excellent, or it may lose money. A year of data can't tell.

The 95% describes the method, not this one interval: if you did this with many samples, 95% of the intervals would contain their true value.

## The t-statistic and the p-value

The **null hypothesis** is the dull explanation, usually that the true mean is 0. The **t-statistic** counts how many standard errors away from it you are:

```
t = average / standard error = 5 / 6.3 = 0.79
```

The **p-value** is the chance of a result at least this far from 0 *if the null hypothesis is true*. For t = 0.79 it's 0.43, so luck alone does this well, or this badly, 43% of the time. By convention, a p-value below 5% is called significant. That needs `|t|` above 1.96. With few samples you need more, because `sd` is uncertain too: 2.26 for 10 values, from Student's t distribution.

The p-value is **not** the chance that the strategy is useless. That also depends on how many good ideas there were to begin with. Suppose that 1 idea in 10 is real, and that your test catches 80% of the real ones. Of 1,000 ideas, 100 are real and 80 pass. The other 900 are useless, and 5% of them, 45, pass as well. So only `80 / 125 = 64%` of your discoveries are real. [Overfitting and validation](/learn/overfitting-and-validation) takes this further.

## Two ways to be wrong

- A **type I error** is a false alarm: you accept a useless strategy. The 5% limit sets how often.
- A **type II error** is a miss: you reject a good one.
- **Power** is the chance of catching a real effect, 1 minus the chance of a miss.

For a given amount of data, a stricter limit means fewer false alarms and more misses. Only more data, or less noise, improves both.

## How much data do you need?

The yearly Sharpe ratio is the yearly mean over the yearly SD. Over `T` years, the mean grows with `T` and the SD with `sqrt(T)`, so:

```
t = Sharpe × sqrt(years)
```

Learn this one. A Sharpe of 1 needs 4 years to reach t = 2, and a Sharpe of 0.5 needs 16.

Even that is optimistic. If the *expected* t is 2, about half of all samples fall short of 1.96, so the power is only 52%. For 80% power you need an expected t of `1.96 + 0.84 = 2.8`:

```
years for 80% power = (2.8 / Sharpe)²     Sharpe 1: 7.8 years
```

The same works for trades. If each makes 0.5 ticks on average with an SD of 10, you need `n = (2 × 10 / 0.5)² = 1,600` of them for t = 2. This is why fast strategies are easier to prove: they collect independent bets sooner.

**Sampling more finely doesn't help the mean.** Cut each day into 78 five-minute returns. The mean and the variance both shrink 78 times, `n` grows 78 times, and t stays the same. Finer sampling does improve the estimate of *volatility*. In a simulated year, its typical error fell from 4.4% to 0.5%.

## When the formula is too optimistic

**Dependence.** If a good day tends to follow a good day, 500 days hold less information than 500 independent ones. Suppose that each value keeps a fraction `r` of the one before (an AR(1), covered in [Time series basics](/learn/time-series-basics)). Then:

```
effective n = n × (1 - r) / (1 + r)
```

With `r = 0.5`, only a third of the sample is left. We tested 20,000 useless series like that, and 26% came out "significant" at 5%.

**Fat tails.** Large moves make the SD itself uncertain, but the t-test copes with symmetric tails quite well. The danger is a **rare large loss**. Take a trade that makes 1 with probability 99%, and loses 99 otherwise. Its true mean is 0. But 100 trades contain no loss at all 37% of the time (`0.99^100`), and then the record looks perfect. No formula can see a loss that hasn't happened yet. Selling options looks like this.

## The bootstrap

What's the standard error of a median, or a drawdown? There may be no handy formula. The **bootstrap** treats your sample as the whole world:

1. Draw `n` values from the sample at random, **with replacement**, so some appear twice and some not at all.
2. Compute the statistic.
3. Repeat 1,000 times or more. The middle 95% of the results is a confidence interval.

Drawing single days destroys any link between neighbours. The **block bootstrap** draws runs of consecutive days instead. On 500 values with `r = 0.5`, a "95%" interval for the mean from single days contained the truth only 73% of the time. With blocks of 20, it was 92%.

## Common mistakes

- **Using the SD where you need the standard error.** One is about a day, the other about the average.
- **Reading "not significant" as "no effect".** With little power, it means that you can't tell.
- **Stopping as soon as t passes 2.** If you check every day, luck gets many chances to cross the line.
- **Counting trades that are really one bet.** 500 stocks bought on the same signal at the same time aren't 500 independent samples.

## In an interview

You may be told a Sharpe ratio and a length of time, and asked if you believe it. Compute `t = Sharpe × sqrt(years)` aloud, then list what makes it too high: dependence, costs, and how many versions were tried. A good sentence is: "A Sharpe of 1 over two years is a t-statistic of 1.4, so I can't rule out luck. I'd want at least four years, or a faster version of the same idea."
