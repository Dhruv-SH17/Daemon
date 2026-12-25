## Prerequisites

- Grids, stability and tridiagonal systems: [numerical methods](/learn/numerical-methods)
- Where the equation comes from: [stochastic calculus](/learn/stochastic-calculus)
- What a put is, and early exercise: [options basics](/learn/options-basics)

## Task

A European put has a formula. An American put, which can be exercised at any time, doesn't. Price both with **finite differences**: put the possible stock prices on a grid, start from the payoff at expiry, and step back to today.

```python
def put_prices(spots: np.ndarray, strike: float, rate: float, vol: float, years: float, american: bool) -> np.ndarray:
```

With `x = log(spot)` and `t` as the time left, the value `V(x, t)` of a European put follows

```
dV/dt = (vol² / 2) d²V/dx² + (rate - vol² / 2) dV/dx - rate V
```

and `V(x, 0) = max(strike - exp(x), 0)`. The American put follows it too, wherever it's better to wait. It's never worth less than `strike - exp(x)`.

## Requirements

- Return the price today for each spot in `spots`, in the same order, as a new array. Don't change `spots`.
- Each price must be within `0.0003 * strike` of the true one. That's 0.03 for a strike of 100.
- Use one grid for all the spots. 2,000 spots must take less than 3 seconds, and a good solution takes a small fraction of that.
- There are no dividends. The rate is continuously compounded.

## Constraints

- `spots`: 1 to 2,000 values, from half the strike to 1.5 times the strike, in any order, with repeats allowed.
- Strike from 50 to 200, rate from 0 to 0.08, volatility from 0.1 to 0.6 and time from 0.1 to 2 years.
- Only NumPy is available, not SciPy.

## Example

With a strike of 100, a rate of 5%, a volatility of 20% and 1 year, at a spot of 100:

| | Price |
|---|---|
| European | 5.57 |
| American | 6.09 |

## Why this matters

Grids and trees are how a bank prices anything that can be exercised early, or whose payoff depends on a barrier. It's a favourite project for quant developer roles, because it tests the maths, the numerical judgement and the code together. Getting an explicit scheme to blow up, and explaining why, teaches more than the formula does.
