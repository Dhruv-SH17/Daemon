Financial data is mostly noise, and you can test thousands of ideas on it in an afternoon. Some of them will look excellent by luck. Most of the work in research is telling those apart from the real ones.

You need [Estimation and testing](/learn/estimation-and-testing) for p-values, t-statistics and the standard error of a Sharpe ratio.

## In-sample and out-of-sample

Data that you used to choose a model is **in-sample**. Data that played no part in it is **out-of-sample**. Only the second tells you how the model will do.

Here's how large the gap can be. We made 250 days of random returns, and regressed them on useless random features:

| Features | R² in-sample | R² out-of-sample |
|---|---|---|
| 5 | 2% | -2% |
| 25 | 10% | -12% |
| 50 | 20% | -25% |

In-sample, `k` useless features "explain" about `k / n` of the variance. A daily R² of 1% would be a very good result for a real signal, so this is an enormous fake one. Out of sample, the model is worse than guessing the average.

## Bias and variance

A model can be wrong in two ways:

- **Bias**: it's too simple to capture the pattern, however much data you have.
- **Variance**: it follows the noise in your sample, so another sample would give another model.

More parameters lower the bias and raise the variance. When the signal is weak, variance is the main danger, so simple models often win. Shrinking the coefficients, as ridge does in [Regression in practice](/learn/regression-in-practice), accepts a little bias for a lot less variance.

## Why you can't shuffle

**K-fold cross-validation** cuts the data into `k` parts, and tests on each after training on the others. The standard version shuffles the rows first. That's fine for independent rows. For time series, it leaks.

Suppose that each row's **label** is the return over the next 20 days. The labels of Monday and Tuesday share 19 of those days. Shuffle, and Tuesday's test row has Monday and Wednesday in the training set. If the features change slowly too, the model finds the neighbours and copies their answer.

We tried it on a random walk, with three slow features that had nothing to do with it, and a model that averages the five most similar rows. With shuffled folds, predictions had a correlation of 0.61 with the truth. With unbroken folds, cleaned as described below, it was about zero.

## Walk-forward, purging and embargo

**Walk-forward** testing copies real life. Train on the past, test on the period that follows, then move both on:

```text
train train train  gap  test
             train train train  gap  test
                          train train train  gap  test
```

What's the gap for? If row `i` has a label that runs to day `i + 20`, the last training labels run into the test period. **Purging** removes every training row whose label overlaps a test label. In real life you couldn't have trained on them anyway, as their labels weren't known yet.

If you also train on data from *after* the test period, as k-fold does, purge on that side too. Then drop a few more rows, an **embargo**, because their features still look back over the test period.

Overlap also shrinks your sample. 1,000 daily rows with 20-day labels hold only about 50 independent ones.

## Testing many ideas

Test 20 useless strategies at the 5% level. The chance that at least one looks significant is `1 - 0.95^20 = 64%`. This is the **multiple testing** problem.

Now pick the best of `N` strategies. Even if none has any edge, the winner looks good. If they're independent, its expected height is:

| N | Best of N, in standard errors |
|---|---|
| 10 | 1.5 |
| 100 | 2.5 |
| 1,000 | 3.2 |

The standard error of a yearly Sharpe ratio is about `1 / sqrt(years)`, or 0.45 for five years. So the best of 100 useless strategies has an expected Sharpe of `2.5 × 0.45 = 1.1`. A colleague who shows you a Sharpe of 1.1 has shown you nothing, until you know how many they tried.

There are three common corrections:

- **Bonferroni**: to test `N` ideas at 5%, require a p-value below `0.05 / N`. For 100 ideas, that's a t-statistic of about 3.5. It controls the chance of *any* false signal, and misses many real ones.
- **False discovery rate**: control the *share* of false signals among those you accept. The drill builds the Benjamini-Hochberg procedure, which does this.
- **Deflated Sharpe ratio**: compare your Sharpe with the expected best of `N`, rather than with zero. It also allows for the length of the record, and for skew and fat tails.

The base rate matters too. Suppose that 1,000 signals are tested at 5%, and 50 are real. If each real one is detected 80% of the time, 40 pass. Of the 950 useless ones, 47.5 pass. So more than half of your "discoveries" are false.

## The test set wears out

You test, you're disappointed, you change something, and you test again. Each round lets the test set influence your choices. After ten rounds, the best result has the luck of ten tries, about 1.5 standard errors. The data is now in-sample, although nobody trained on it.

So use three parts. **Train** fits the parameters. **Validation** chooses between models, as often as you like. The **test** set is opened once, at the end. Write down every variant that you try, because `N` counts all of them, including the ones that your colleagues tried on the same data.

## Better habits

- **Start with a reason.** Who's on the other side of the trade, and why do they accept losing? An idea with an economic reason needs less evidence than one that came out of a search.
- **Use fewer parameters.** Each one is another chance to fit noise.
- **Prefer a plateau to a peak.** If a 20-day window works, and 18 and 22 don't, it was luck.
- **Check it elsewhere**: other markets, other periods, similar instruments.

## Common mistakes

- **Scaling or choosing features on all the data before splitting it.** Do that inside each training set.
- **Counting only the final model in `N`.** Count every setting that you looked at.
- **Purging one side only in k-fold.**
- **Thinking that cross-validation protects you from multiple testing.** Picking the best of 1,000 cross-validated scores is still picking the luckiest.

## In an interview

You may be told, "I tried some parameters, and the best has a Sharpe of 1.5. Would you trade it?" Ask how many, over how long, and whether the test data was ever used to choose. A good sentence is: "With 100 tries over four years, I'd expect the best to reach about 1.25 with no edge at all, so 1.5 is weak evidence."
