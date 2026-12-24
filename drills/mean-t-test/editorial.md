Drop the missing days, then it's one line for each figure. `np.std` divides by `n` unless you pass `ddof=1`. pandas has the opposite default, so say which one you mean.

For the p-value, `2 * (1 - cdf(t))` is right on paper. In doubles, `cdf(t)` rounds to exactly 1 when `t` is above about 8.3, and the p-value comes out as 0. Even at `t = 6`, most of the digits are gone. `erfc` computes the tail directly, so nothing cancels.

**Follow-ups**

- **Why the normal distribution, and not Student's t?** With an estimated SD, the exact distribution for normal data is Student's t with `n - 1` degrees of freedom. With 10 values, the 5% limit is 2.26 instead of 1.96. By 100 values it hardly matters.
- **What does the test assume?** That the days are independent. If they aren't, the standard error is wrong, usually too small.

**Say it aloud:** "The SD tells me how much one day varies. The standard error tells me how much my average would vary if I ran it again."
