## Prerequisites

**What you should already know**

- What call and put options pay at expiry
- Mean, variance and standard deviation
- How to generate random numbers with `<random>`

**What to study first**

- [Monte Carlo methods for option pricing](https://en.wikipedia.org/wiki/Monte_Carlo_methods_for_option_pricing)
- [Standard error](https://en.wikipedia.org/wiki/Standard_error), and how it falls as you add samples
- [Antithetic variates](https://en.wikipedia.org/wiki/Antithetic_variates)
- [Geometric Brownian motion](https://en.wikipedia.org/wiki/Geometric_Brownian_motion), the model for the stock price
- In Daemon: problem 19, Running Statistics

## Task

Price a European option by **Monte Carlo** simulation: generate many random final stock prices, average the payoffs, and discount to today. Return the estimate with its **standard error**, which says how far off it's likely to be.

```cpp
enum class OptionType { Call, Put };

struct Option {
    OptionType type;
    double spot;    // S
    double strike;  // K
    double rate;    // r, continuously compounded
    double vol;     // sigma, per year
    double expiry;  // T, in years
};

struct McResult { double price; double std_error; };

template <class NormalSource>
McResult mc_price(const Option& o, std::size_t paths, NormalSource&& next_normal);

template <class NormalSource>
McResult mc_price_antithetic(const Option& o, std::size_t pairs, NormalSource&& next_normal);
```

`next_normal()` returns the next independent draw from the standard normal distribution, as a `double`.

## The model

Under the Black-Scholes model, a normal draw `z` gives this price at expiry:

```
S_T = S * exp((r - sigma^2 / 2) * T + sigma * sqrt(T) * z)
```

The discounted payoff is `exp(-r * T) * max(S_T - K, 0)` for a call, and `exp(-r * T) * max(K - S_T, 0)` for a put.

## Requirements

**`mc_price`** turns each draw into one discounted payoff, giving `paths` samples.

**`mc_price_antithetic`** uses each draw `z` twice, once as `z` and once as `-z`. This is the method of **antithetic variates**: if one path of the pair is unluckily high, the other is low, and their errors partly cancel. The average of the pair's two discounted payoffs is **one sample**, giving `pairs` samples.

For both functions, with `n` samples:

- `price` is the mean of the samples.
- `std_error` is `s / sqrt(n)`, where `s` is the sample standard deviation (dividing by `n - 1`).
- `next_normal` is called exactly `n` times. Call the caller's object, not a copy, so that its state moves on.
- Throw `std::invalid_argument`, without calling `next_normal`, if `n < 2`.
- The results must match these definitions to within 1e-9, for up to a million samples. The exception is a set of samples that are all equal, where a `std_error` of up to 1e-6 is accepted, but not NaN.

## Constraints

- `spot`, `strike` and `expiry` are positive, and `vol >= 0`. Spots and strikes are around 100.
- `next_normal` may be a stateful lambda or function object, and may not be copyable.

## Example

```cpp
std::mt19937_64 rng(1);
std::normal_distribution<double> normal;
auto next = [&] { return normal(rng); };

Option o{OptionType::Call, 100, 100, 0.05, 0.2, 1.0};  // the closed-form price is 10.4506
mc_price(o, 200'000, next);             // about 10.45, with a standard error near 0.033
mc_price_antithetic(o, 100'000, next);  // the same number of payoffs, with an error near 0.023
```

## Why this matters

Banks use Monte Carlo for products with no closed form, such as options on several assets or on an average price. A European option is where you test the engine, because the right answer is known.

A price without an error estimate is of little use, and a wrong estimate is worse. Treating the two halves of a pair as separate samples is a classic mistake: the price is still right, so nothing looks broken. The tests check that the reported errors match the real ones.
