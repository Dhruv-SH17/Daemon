The coefficient's error is `(X'X)⁻¹ X'e`, so its variance is a **sandwich**: `(X'X)⁻¹` on both sides, and the variance of `X'e` in the middle. Ordinary standard errors assume that the middle is `s² X'X`. White estimates it from the residuals, time by time. Newey-West also adds the products of errors at nearby times.

Multiplying each row of `X` by its residual gives `u`. Then each lag is a single matrix product, `u[lag:].T @ u[:-lag]`. The cost is O(lags × nk²).

**Why the falling weights?** Without them, `S` can have negative values on its diagonal, and you'd take the square root of a negative variance. The weights 1 - l/(lags + 1) guarantee that it can't happen.

**Follow-ups**

- **How many lags?** At least as many as the overlap: returns over `h` steps, sampled at every step, are linked for `h - 1` lags. Without overlap, a common rule of thumb is `4 × (n/100)^(2/9)`, which is 6 or 7 for 1,000 rows.
- **Is it enough?** Not quite. The falling weights understate the longer lags, and the estimate is noisy, so t-statistics are still somewhat too large. Non-overlapping data is a good second opinion.
- **Do the coefficients change?** No, only their standard errors do.

**Say it aloud:** "Correlated errors don't bias my beta, but they make the ordinary standard error wrong, usually too small."
