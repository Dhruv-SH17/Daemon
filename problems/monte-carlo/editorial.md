## Approach

A European payoff depends only on the final price, and the Black-Scholes model gives that price exactly from one normal draw. So there's no need to simulate small time steps, and no error from doing so.

Both functions are "average `n` independent samples". They differ only in what a sample is. The solution puts the averaging in one helper, and passes in a lambda that produces the next sample.

## The standard error

By the central limit theorem, the mean of `n` independent samples has an error that's roughly normal, with standard deviation `s / sqrt(n)`. About 95% of the time, the true price is within two standard errors.

The word **independent** matters. The two halves of an antithetic pair use the same draw, so they aren't independent. Different pairs are. Average each pair first, then apply the formula to the pair averages.

What if you treat the `2n` payoffs as separate samples? The price doesn't change, but the error does. For the at-the-money call in the tests, the correlation within a pair is about -0.5. The naive formula ignores that, and overstates the error by a factor of about 1.4. If the correlation were positive, it would understate the error, which is more dangerous.

## How much antithetic variates help

Let `rho` be the correlation between the two halves. For the same number of payoffs, the standard error is multiplied by `sqrt(1 + rho)`:

| Option (S = 100, r = 5%, vol 20%, 1 year) | `rho` | Error ratio |
|---|---|---|
| Call, K = 80 | -0.88 | 0.34 |
| Call, K = 100 | -0.50 | 0.71 |
| Call, K = 140 | -0.03 | 0.98 |

- For any payoff that only rises or only falls with `z`, `rho` isn't positive, so the method can't hurt.
- The more nearly linear the payoff is, the more it helps. Far out of the money, most pairs are zero on both sides, or non-zero on only one.
- For a payoff that is symmetric in `z`, both halves are the same. `rho` is 1, and half the work is wasted. A straddle (a call plus a put at the same strike) comes close to that.

## Numerical details

- Welford's method gives the mean and variance in one pass, without storage. Its variance can't be negative. "Mean of squares minus square of the mean" can come out slightly below zero when all the samples are equal, and the square root is then NaN.
- Compute the drift, `sigma * sqrt(T)` and the discount factor once, outside the loop.
- Take the source by reference. If you copy a random generator, the next call by the caller repeats the same numbers, and results that should be independent are identical.

## Complexity

O(n) time and O(1) memory. The error falls as `1 / sqrt(n)`, so one more decimal digit costs 100 times as many paths.

## Follow-up questions

- **What other variance reduction methods are there?** Control variates subtract something with a known mean, such as the final stock price. Importance sampling moves the draws to where the payoff is non-zero, and suits far out-of-the-money options. Stratified sampling spreads the draws evenly.
- **What about quasi-Monte Carlo?** Low-discrepancy points such as Sobol sequences fill the space more evenly than random ones. The error can fall nearly as fast as `1 / n`. The points aren't independent, so you need several randomised sets to estimate the error.
- **How would you run this on many threads?** Give each thread its own generator with a separate stream, then merge the counts, means and `m2` values. Sharing one generator needs a lock, and giving threads the same seed repeats the same paths.
- **How would you get the Greeks (sensitivities)?** Reprice with a bumped input and the **same** draws, so that the noise mostly cancels. You can also differentiate the payoff along each path, but that fails for digital options, where the payoff jumps.
- **Why might results differ between compilers with the same seed?** The standard fixes the output of `std::mt19937_64`, but not the algorithm behind `std::normal_distribution`. Many libraries ship their own normal generator to keep results reproducible.
