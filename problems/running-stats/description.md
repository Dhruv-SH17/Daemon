## Prerequisites

**What you should already know**

- Mean, variance and standard deviation, and why the sample variance divides by `n - 1`
- That a `double` holds about 16 significant digits

**What to study first**

- [Catastrophic cancellation](https://en.wikipedia.org/wiki/Catastrophic_cancellation): what happens when you subtract two nearly equal numbers
- [Algorithms for calculating variance](https://en.wikipedia.org/wiki/Algorithms_for_calculating_variance). This page includes the method you need, so skip it if you'd like to work it out yourself
- [Exponential moving averages](https://en.wikipedia.org/wiki/Exponential_smoothing), and what a half-life is

## Task

Write two streaming accumulators. Each sees one value at a time and can't go back to earlier ones.

```cpp
class RunningStats {
public:
    void add(double x);
    void merge(const RunningStats& other);
    std::uint64_t count() const;
    double mean() const;
    double variance() const;
};

class Ewma {
public:
    explicit Ewma(double half_life_ns);
    void add(std::int64_t t_ns, double x);
    double value() const;
};
```

## `RunningStats`

- `mean()` returns 0 when there are no values.
- `variance()` is the **sample variance**: the sum of squared deviations from the mean, divided by `count - 1`. It returns 0 when there are fewer than two values, and is never negative or NaN.
- `a.merge(b)` leaves `a` as if it had also seen every value added to `b`. It doesn't change `b`, unless both are the same object. Either side may be empty, and `a.merge(a)` counts every value twice.
- Repeated merging can take the count well past 2^32. It will stay below 2^53.

**Accuracy.** The tests use values around 1e9 with a spread between 1 and 100. The mean must be within a relative error of 1e-12, and the variance within 1e-6.

## `Ewma`

An exponentially weighted moving average gives recent values more weight. Ticks don't arrive at regular intervals, so the weight here depends on the time elapsed. After a value `x_i` arrives at time `t_i`, its weight at a later time `t` is

```
w_i = 2 ^ (-(t - t_i) / half_life)
```

`value()` is the weighted mean, `sum(w_i * x_i) / sum(w_i)`, over all values so far, with `t` set to the time of the latest one.

- `value()` returns 0 when there are no values.
- Values with the same timestamp have equal weight.
- The constructor throws `std::invalid_argument` unless `half_life_ns` is greater than 0.
- `add` throws `std::invalid_argument`, and changes nothing, if `t_ns` is earlier than the latest timestamp.
- Timestamps are nanoseconds since 1970, so they are around 1.7e18. They are never negative. The result must be within a relative error of 1e-9.

## Constraints

- Every operation takes constant time, and neither class allocates memory.
- Inputs are finite.

## Example

```cpp
RunningStats s;
for (double x : {4.0, 7.0, 13.0, 16.0}) s.add(x);
s.mean();      // 10
s.variance();  // 30

Ewma e(10);
e.add(0, 1);
e.add(10, 3);  // the first value now has weight 0.5
e.value();     // (0.5 * 1 + 1 * 3) / 1.5 = 2.3333...
```

## Why this matters

Volatility estimates, z-scores and latency reports all need a running mean and variance. The obvious formula works on small test data, and then returns nonsense, or even a negative variance, on real prices or timestamps.

Merging lets you split the work across threads or days. Interviewers like this problem because it shows whether you think about floating-point error, and not only about the algebra.
