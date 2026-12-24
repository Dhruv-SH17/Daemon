Subtract the mean once, then each lag is a dot product of the series with a shifted copy of itself. The cost is O(n × max_lag), which is fine for a few dozen lags.

Two shortcuts give slightly different numbers:

- `np.corrcoef(x[k:], x[:-k])` uses a separate mean and variance for each slice. It's close for long series, but wrong for short ones or for large lags.
- Dividing the top by `n - k` and the bottom by `n` removes a little bias, but the values at long lags become very noisy.

The band is the standard error of a correlation measured on pure noise, `1 / sqrt(n)`, times 2. So about 1 lag in 20 falls outside it by luck. One significant lag at 17 means nothing. Lag 1 is another matter, especially if you know what could cause it.

**Say it aloud:** "I'd plot the autocorrelation of the returns, not the prices, and I'd expect one false alarm in every twenty lags."
