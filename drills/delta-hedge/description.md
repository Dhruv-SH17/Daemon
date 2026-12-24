## Task

A trader sells one call option, then **delta hedges**: they hold just enough stock to cancel the option's sensitivity to the stock price, and adjust it as the price moves. Simulate the hedge along one price path, and return the final profit or loss.

```cpp
double hedged_call_pnl(std::span<const double> path, double strike, double sigma, double expiry);
```

`path` holds `n + 1` stock prices at equally spaced times. `path[0]` is today, and `path[n]` is the price at `expiry`. The interest rate is 0.

## Requirements

- Today, sell one European call at its Black-Scholes price for `sigma`.
- At each of the times 0 to `n - 1`, set the stock holding to the option's Black-Scholes delta at that moment. Use the price then, the time that remains then, and `sigma`.
- At expiry, sell the stock and pay `max(path[n] - strike, 0)` to the option's owner.
- Return the total cash made or lost. Trading costs nothing, and any fraction of a share is allowed.
- `path` has at least 2 prices, and all inputs are positive. `norm_cdf` is provided. The tests allow an error of 1e-8.

## Example

```cpp
const std::vector<double> flat{100, 100};
hedged_call_pnl(flat, 100, 0.2, 0.25);  // 3.98776: keeps the whole price
const std::vector<double> up{100, 110};
hedged_call_pnl(up, 100, 0.2, 0.25);    // 3.98776 + 0.51994 * 10 - 10 = -0.81285
```

Once it works, look at the statistics that the last test reports. They show what hedging does, and what it can't do.
