Add one die at a time. If you know the distribution for `n - 1` dice, then for each total `s`, a share `1/sides` of its probability moves to each of `s + 1` up to `s + sides`. This is a **convolution**, and it works for the sum of any independent whole-number quantities.

There are `dice × sides` totals and `dice` rounds, with `sides` steps each, so the time is `O(dice² × sides²)`. A running sum of the last `sides` values removes one factor of `sides`.

- **Updating in place** lets one die be added several times, because you read values that you've just written. The coin change problem relies on the same detail.
- **Counting outcomes in integers** is exact for a few dice, but `6^25` doesn't fit in 64 bits. Probabilities in `double` stay accurate, because everything added is positive.

As a check, 100 dice have mean 350 and SD 17.08. The normal approximation gives `P(total >= 400)` as 0.0019, using 399.5. The exact answer is 0.0018.

**Say it aloud:** "The distribution of a sum of independent things is a convolution, so I build it up one die at a time in quadratic time instead of listing 6 to the n outcomes."
