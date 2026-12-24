Many people know the idea and still get the details wrong under pressure. Learn one template that you can prove, and learn to spot the questions where there's no array at all.

**Recognise it by** sorted data, or by "smallest rate that", "earliest time by which" and "minimise the maximum".

## Think "first true"

Picture a row of answers to a yes/no question, where all the "no"s come first. Such a condition is called **monotonic**.

```text
value     10 20 20 30 45 60
>= 30 ?    F  F  F  T  T  T
                    ^ first true
```

```cpp
// The first i in [lo, hi) for which test(i) is true, or hi if there's none.
template <class Test>
long long first_true(long long lo, long long hi, Test test) {
    while (lo < hi) {
        const long long mid = lo + (hi - lo) / 2;
        if (test(mid)) hi = mid;  // mid might be the first, so keep it
        else lo = mid + 1;        // mid isn't, so drop it
    }
    return lo;
}
```

The answer is always in `[lo, hi]`, and the range shrinks every time because `mid < hi`. A million items take about 20 steps.

- First item >= x: test `v[i] >= x`. This is `std::lower_bound`.
- First item > x: test `v[i] > x`. This is `std::upper_bound`. The difference between the two counts the copies of x.
- Last item that passes: find the first that fails, and subtract 1.

## Searching on the answer

Sometimes you can't compute the answer, but you can **check** a candidate, and if one works, every larger one does too. Then search the candidates.

```cpp
// The smallest capacity that carries all the batches, in order, in at most `trips` trips.
long long smallest_capacity(const std::vector<int>& batches, int trips) {
    const auto enough = [&](long long capacity) {
        int used = 1;
        long long load = 0;
        for (int b : batches) {
            if (load + b > capacity) ++used, load = 0;
            load += b;
        }
        return used <= trips;
    };
    const long long largest = *std::max_element(batches.begin(), batches.end());
    const long long total = std::accumulate(batches.begin(), batches.end(), 0LL);
    return first_true(largest, total, enough);  // `total` always works
}
```

The cost is one check per halving, O(n log(range)). A range of 10^18 needs only about 60 checks.

For real numbers, halve the range a fixed number of times, such as 100, instead of waiting for `hi - lo` to become tiny. This is **bisection**, the safety net in the [implied volatility solver](/problems/implied-vol).

## Common mistakes

- **Mixing templates.** `lo <= hi` goes with `hi = mid - 1`. `lo < hi` goes with `hi = mid`.
- **`lo = mid`.** When `hi` is `lo + 1`, `mid` equals `lo` and nothing changes, so it loops for ever.
- **Starting `hi` at `size - 1`** when "none" is a possible answer.
- **Returning any match** when there are repeats and you need the first.
- **`(lo + hi) / 2`**, which can overflow, and totals in the check that can too.
- **`std::lower_bound` on a `std::set`.** It walks node by node, so it's O(n). Use `s.lower_bound(x)`.

## In an interview

Give the two facts that justify it: "I can check a candidate in O(n), and if one works, all larger ones work. So I'll binary search on the answer." Then trace a range of two items by hand. That catches nearly every bug.
