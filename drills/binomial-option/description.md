## Task

Price an option by building a tree of possible stock prices, then working backwards from expiry.

```cpp
enum class Kind { call, put };
enum class Style { european, american };  // american: can be exercised at any time

double binomial_price(Kind kind, Style style, double spot, double strike,
                      double rate, double sigma, double expiry, int steps);
```

## The model

Split the time to expiry into `steps` equal periods of length `dt = expiry / steps`. In each one, the stock is multiplied by `u` or by `d`:

```text
u = exp(sigma * sqrt(dt))
d = 1 / u
p = (exp(rate * dt) - d) / (u - d)      the probability used for "up"
```

1. At expiry, the option is worth its payoff: `max(S - K, 0)` for a call, and `max(K - S, 0)` for a put.
2. One step earlier, it's worth the average of its two next values, weighted by `p` and `1 - p`, then multiplied by `exp(-rate * dt)`.
3. An American option can also be exercised at each step, including at the start. It's worth the larger of the value from step 2 and the payoff now.
4. Repeat until you reach today.

## Requirements

- The result must match this tree to within 1e-8. It isn't exactly the Black-Scholes price, but gets closer as `steps` grows.
- Use O(`steps`) memory and O(`steps`^2) time.
- All inputs are positive, except that `rate` may be 0. `steps` is at least 1. The inputs always give `0 < p < 1`.

## Example

```cpp
// One step: u = 1.2214, d = 0.8187, p = 0.5775. The call is worth 22.14 or 0 at expiry.
binomial_price(Kind::call, Style::european, 100, 100, 0.05, 0.2, 1, 1);  // 12.1622849646
```
