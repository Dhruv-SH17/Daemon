## Task

Write the Black-Scholes formula from memory, including the normal distribution function that it needs.

```cpp
enum class Kind { call, put };

double norm_cdf(double x);
double bs_price(Kind kind, double spot, double strike, double rate, double sigma, double expiry);
```

## Requirements

**`norm_cdf(x)`** is the probability that a standard normal variable is below `x`. It must be within a **relative** error of 1e-9 for `x` from -30 to 30. For `x = -10` the answer is about 7.6e-24, so a method that's only accurate to 1e-16 in absolute terms isn't good enough.

**`bs_price`** is the value of a European option on a stock that pays no dividends:

```text
d1   = (ln(S / K) + (r + sigma^2 / 2) * T) / (sigma * sqrt(T))
d2   = d1 - sigma * sqrt(T)
call = S * N(d1) - K * exp(-r * T) * N(d2)
put  = K * exp(-r * T) * N(-d2) - S * N(-d1)
```

- `spot` and `strike` are positive. `sigma` and `expiry` are at least 0, and either may be exactly 0.
- When `sigma * sqrt(expiry)` is 0, nothing is uncertain. The price is `max(S - K * exp(-r * T), 0)` for a call and `max(K * exp(-r * T) - S, 0)` for a put.
- The price must be within 1e-9, and never NaN.

## Example

```cpp
norm_cdf(0);                                   // 0.5
norm_cdf(1.96);                                // 0.97500...
bs_price(Kind::call, 100, 100, 0.05, 0.2, 1);  // 10.4505835722
bs_price(Kind::put, 100, 100, 0.05, 0.2, 1);   // 5.5735260223
```
