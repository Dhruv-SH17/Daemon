## Why the textbook formula fails

The variance is also "mean of the squares minus square of the mean", which suggests keeping `sum(x)` and `sum(x * x)`. That is correct algebra, but bad arithmetic. For values near 1e9, the squares are near 1e18. A `double` has about 16 significant digits, so each square is already rounded to the nearest 128. The variance of 30 is lost in that error. Subtracting two nearly equal numbers and keeping only the noise is called **catastrophic cancellation**. The result can even be negative, and its square root is then NaN.

## Welford's method

Keep the mean and `m2`, the sum of squared deviations from the current mean:

```cpp
delta = x - mean;          // deviation from the old mean
mean += delta / n;
m2   += delta * (x - mean);  // old deviation times new deviation
```

Every quantity added to `m2` is about the size of the spread, not of the values. Both factors have the same sign, so `m2` never decreases and the variance can't be negative.

## Merging

Let `delta = mean_b - mean_a`. Then

```
n    = na + nb
mean = mean_a + delta * nb / n
m2   = m2_a + m2_b + delta^2 * na * nb / n
```

The last term is the spread between the two groups. Adding one value is the special case `nb = 1`, `m2_b = 0`. Two traps:

- `na * nb` can overflow an integer once the counts pass 2^32, so work in `double`.
- In `a.merge(a)`, updating a member of `a` also changes `other`. Copy `other` first.

## The EWMA

When time moves on by `dt`, every old weight is multiplied by the same factor, `d = 2^(-dt / half_life)`. The weighted mean doesn't change, and only the total weight does. So it's enough to store the total weight `W` and the mean:

```
W     = W * d + 1
mean += (x - mean) / W
```

This has the same shape as Welford's mean update, with a weight in place of the count.

Subtract timestamps as integers. Near 1.7e18, neighbouring `double` values are 256 apart, so converting first would round every gap to a multiple of 256 ns.

## Complexity

Every operation takes O(1) time and memory. The EWMA's cost is mostly the `exp2` call.

## Follow-up questions

- **Many systems use `value += alpha * (x - value)`. What's the difference?** That form has a fixed weight per tick, so a burst of ticks counts for more than its share of time. Using `alpha = 1 - d` corrects for time, but then a tick with the same timestamp as the last one has no weight at all. It also gives the first value extra weight. Each convention is valid, so ask which one is wanted.
- **How would you compute a variance over a sliding window?** You can run Welford's update backwards to remove the oldest value, but errors build up. Recompute from the window now and then, or keep block summaries and merge them.
- **How would you make this fast for a large array?** Run several accumulators in SIMD lanes, then merge them. That also removes the dependency between consecutive iterations. The division can be avoided by using a two-pass method on blocks.
- **What about `-ffast-math`?** It lets the compiler treat floating-point addition as associative. That can undo compensated algorithms such as Kahan summation, so be careful with it in numerical code.
- **How do you get skew and kurtosis?** Track the third and fourth central moments. Similar update and merge formulas exist.
