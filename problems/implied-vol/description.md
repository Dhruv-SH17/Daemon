## Prerequisites

**What you should already know**

- What call and put options are
- What volatility means, roughly
- Derivatives, and the idea of finding a root of a function

**What to study first**

- [The Black-Scholes formula](https://en.wikipedia.org/wiki/Black%E2%80%93Scholes_model) and [the Greeks](https://en.wikipedia.org/wiki/Greeks_(finance)), especially vega
- [Newton's method](https://en.wikipedia.org/wiki/Newton%27s_method), including when it fails
- [Bisection](https://en.wikipedia.org/wiki/Bisection_method), which is slower but always works
- [`std::erfc`](https://en.cppreference.com/w/cpp/numeric/math/erfc), for the normal distribution

## Task

The **Black-Scholes** formula turns a volatility into an option price. Traders usually need the reverse: the market gives a price, and they want the volatility that explains it. This is the **implied volatility**, and it has no simple closed form, so you must solve for it numerically.

```cpp
enum class OptionType { Call, Put };

struct Option {
    OptionType type;
    double spot;    // S
    double strike;  // K
    double rate;    // r, continuously compounded, may be negative
    double expiry;  // T, in years
};

double bs_price(const Option& o, double sigma);
std::optional<double> implied_vol(const Option& o, double price);
```

## The formula

For a European option on an asset that pays no dividends, with `N` the standard normal cumulative distribution function:

```
d1   = (log(S / K) + (r + sigma^2 / 2) * T) / (sigma * sqrt(T))
d2   = d1 - sigma * sqrt(T)
call = S * N(d1) - K * exp(-r * T) * N(d2)
put  = K * exp(-r * T) * N(-d2) - S * N(-d1)
```

**Vega**, the derivative of the price with respect to `sigma`, is the same for both: `S * n(d1) * sqrt(T)`, where `n(x) = exp(-x^2 / 2) / sqrt(2 * pi)`.

## Requirements

**`bs_price`** returns the price to within 1e-9. When `sigma` is 0 it returns the lower bound from the table below.

**`implied_vol`** returns `std::nullopt` in these cases:

- The price isn't strictly between the no-arbitrage bounds. Outside them, someone could make a riskless profit, and no volatility fits.
- The price is NaN.
- The volatility would have to be above 5.0 (500%).

| | Lower bound | Upper bound |
|---|---|---|
| Call | `max(S - K * exp(-r * T), 0)` | `S` |
| Put | `max(K * exp(-r * T) - S, 0)` | `K * exp(-r * T)` |

Otherwise it returns a volatility `v`, with `0 < v <= 5`, that meets both of these tolerances:

1. The price error, `|bs_price(o, v) - price|`, is at most **1e-8**.
2. If vega at the true volatility is at least 0.01, then `v` is within **1e-6** of the true volatility.

When vega is almost zero, a wide range of volatilities gives the same price to within rounding, so only the first tolerance applies.

**Speed.** On typical inputs it must take at most half the time of a plain bisection. The test compares it with one that starts from `[0, 5]` and stops once the price error is under 1e-9. Newton's method needs far fewer steps, but on its own it diverges on some of the tested inputs.

## Constraints

- `spot`, `strike` and `expiry` are positive and finite, and `sigma >= 0`. Spots and strikes are at most 1000.
- Tested prices are never within 1e-6 of a bound, except for ones that are exactly equal to it.

## Example

```cpp
Option o{OptionType::Call, 100, 100, 0.05, 1.0};
bs_price(o, 0.2);               // 10.450583572...
implied_vol(o, 10.4505835722);  // 0.2, to within 1e-6
implied_vol(o, 100.0);          // nullopt: a call can't be worth as much as the stock
implied_vol(o, 4.0);            // nullopt: below 100 - 100 * exp(-0.05) = 4.877
```

## Why this matters

Options desks quote and compare in volatility, and refit their volatility surfaces from live quotes all day. The solver runs a huge number of times, on inputs that include stale and crossed quotes. One infinite loop or NaN can spread through everything downstream.

It's also a favourite exercise for quant developer roles, because the ten-line Newton version passes the obvious tests and then fails on a deep out-of-the-money option.
