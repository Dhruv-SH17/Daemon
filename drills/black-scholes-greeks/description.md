## Task

The **Greeks** say how an option's price reacts when one input changes. Compute all five from the Black-Scholes formula.

```cpp
enum class Kind { call, put };
struct Greeks { double delta, gamma, vega, theta, rho; };

Greeks bs_greeks(Kind kind, double spot, double strike, double rate, double sigma, double expiry);
```

| Greek | Meaning | Unit here |
|---|---|---|
| `delta` | Change in price per 1 rise in the spot | |
| `gamma` | Change in delta per 1 rise in the spot | |
| `vega` | Change in price as `sigma` rises | Per 1.00 of volatility, so 100 percentage points |
| `theta` | Change in price as time passes, with the expiry date fixed | Per year. Usually negative |
| `rho` | Change in price as `rate` rises | Per 1.00 of rate |

## Requirements

- Use the closed formulas, not finite differences. The results must be within 1e-8. You can derive them, or look them up in the lesson.
- All inputs are positive, except that `rate` may be 0.
- `norm_cdf` and `norm_pdf` are provided.

## Example

```cpp
const Greeks g = bs_greeks(Kind::call, 100, 100, 0.05, 0.2, 1);
// delta 0.63683, gamma 0.018762, vega 37.524, theta -6.4140, rho 53.232
```
