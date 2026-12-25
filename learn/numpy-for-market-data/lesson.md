Research code spends its time on long arrays of prices, sizes and times. NumPy makes that quick to write and nearly as fast as C++, as long as you think in whole arrays. It also fails quietly: most NumPy mistakes give a wrong number, not an error.

The timings here are from one laptop, with Python 3.14 and NumPy 2.5.

## Arrays and types

An array is one block of memory, where every item has the same type, called its **dtype**. The most common ones are `float64`, a C++ `double`, and `int64`.

```python
a = np.array([1, 2, 3])            # int64
np.array([1, 2, np.nan])           # float64: NaN is a float
a[0] = 7.9                         # a is still int64, so this stores 7
np.array([2**62, 2**62]).sum()     # -9223372036854775808
```

Integer arrays have no way to say "missing", and they wrap round without a warning when they overflow. `float64` holds every whole number up to 2^53, about 9e15. A time in nanoseconds since 1970 is about 1.8e18, so **never pass nanosecond times through floats**.

## Vectorising

Adding up the squares of 1,000,000 values:

| Code | Time |
|---|---|
| A loop over the array | 154 ms |
| A loop over a list of the same values | 31 ms |
| `(x * x).sum()` | 1 ms |

A loop over an array is the slowest of the three, because each step has to make a Python object. So use whole-array operations, or convert with `tolist()` if you really need a loop.

Decisions become **masks**, which are arrays of True and False:

```python
big = size > 1000
volume = size[big].sum()
signed = np.where(is_buy, size, -size)
```

Combine masks with `&`, `|` and `~`, and put brackets round each comparison: `(size > 100) & (price > 10)`.

## Broadcasting

Two arrays of different shapes can be combined if, counting from the **last** dimension, each pair of lengths is equal or one of them is 1. The dimension of length 1 is repeated.

```python
prices.shape                       # (250, 40): days and symbols
prices - prices.mean(axis=0)       # (250, 40) with (40,): fine
prices - prices.mean(axis=1)       # (250, 40) with (250,): ValueError
prices - prices.mean(axis=1, keepdims=True)    # (250, 40) with (250, 1): fine
```

`axis=0` means "add up along the days", so there's one result for each symbol.

The dangerous case is a shape of `(n,)` with `(n, 1)`. There's no error. You get an `n` by `n` table.

## Views and copies

A slice is a **view**: it shares memory with the original. Selecting with a mask or a list of positions makes a **copy**.

```python
a = np.arange(5)
b = a[1:3]
b[0] = 99            # a is now [0, 99, 2, 3, 4]

a[a > 2][0] = 0      # changes a temporary copy, so nothing happens to a
a[a > 2] = 0         # changes a
```

If a function must not change its input, be careful with `x[...] =` and `x +=`.

Repeated positions are another trap. `total[k] += size` adds only **once** for each position in `k`, however often it appears. Use `np.add.at(total, k, size)`. The drill [Volume at Each Price](/drills/volume-by-price) is about this.

## Running totals and windows

Three tools replace most loops:

- `np.cumsum(x)`: the running total.
- `np.maximum.accumulate(x)`: the highest value so far. It gives [drawdowns](/drills/worst-drawdown), and with positions instead of values, [the latest valid price](/drills/fill-gaps-forward).
- `np.diff(x)`: changes from one item to the next. The result is one shorter.

A running total turns any window into one subtraction, whatever its length:

```python
total = np.concatenate(([0.0], np.cumsum(x)))
rolling = (total[w:] - total[:-w]) / w       # the mean of each full window of w
```

For short windows, `np.lib.stride_tricks.sliding_window_view(x, w)` gives a view with one window in each row, which you can pass to any function with `axis=1`.

Some loops can't be replaced this way. If each step depends on the previous **result**, such as a position with a limit, write a loop, and compile it with Numba or C++ if it's slow.

## NaN

NaN isn't equal to anything, including itself. Test for it with `np.isnan`. It spreads through sums, `max` and running totals: after one NaN, the rest of a `cumsum` is NaN. `np.nansum`, `np.nanmean` and `np.nanmax` skip it.

Every comparison with NaN is False, except `!=`, which is True. So `price > limit` quietly treats a missing price as "not above".

## Numbers that go wrong

- **Running totals build up error.** Add 0.1 ten million times with `cumsum`, and the total is off by 0.00016. `sum` is far more accurate, because it adds in pairs of blocks.
- **`float32` runs out early.** Adding up 16,777,217 ones as `float32` gives 16,777,216. Pass `dtype=np.float64` to `sum`.
- **Subtracting large, close numbers loses digits.** The variance as "mean of squares minus square of the mean" fails for prices near 1,000,000. Subtract a typical price first.
- **`np.std` divides by n.** For the sample version, which pandas uses, pass `ddof=1`.

## Common mistakes

- **Growing an array with `np.append` in a loop.** Each call copies everything. Collect in a list, and convert once.
- **Comparing floats with `==`.** Use `np.isclose`.
- **Looking ahead.** `x - x.mean()` uses the mean of the whole period, including the future. A signal may only use what was known at the time.
- **Forgetting memory order.** Arrays are stored row by row. Adding up the rows of a 4,000 by 4,000 array one at a time took 11 ms, and the columns took 29 ms.

## In an interview

Say the shapes aloud as you write: "This is days by symbols, so I take the mean over axis 0." Mention what happens with NaN and at the start of a window before you're asked. If the interviewer wants it faster, a running total is usually the first answer, and its rounding error is the follow-up. [Rolling Statistics Without a Loop](/problems/rolling-window-statistics) covers both.
