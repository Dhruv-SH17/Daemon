The Black-Scholes formula turns five numbers into the price of an option. Almost every options system uses it, or something built on it. As a developer you should be able to write it, say what each part means, and explain what the derivatives of the price, called the **Greeks**, are for.

It continues from [Options basics](/learn/options-basics). You'll also need the normal distribution, from [Variance and distributions](/learn/variance-and-distributions).

## Volatility

**Volatility**, written *sigma*, measures how much a price moves. It's the standard deviation of the return over one year. A return here is the log of the price ratio, which is close to the percentage change when that's small.

A stock with a volatility of 20% has a typical yearly move of about 20%, up or down. For a shorter time, scale by the **square root** of time, because it's variance that adds up from day to day:

```text
typical move over T years = sigma * sqrt(T)
one trading day:  20% * sqrt(1/252) = 1.26%       a year has about 252 trading days
```

A handy version: divide the yearly volatility by 16, because the square root of 252 is about 16.

## The formula

For a European option on a stock with no dividends:

```text
d1   = (ln(S / K) + (r + sigma^2 / 2) * T) / (sigma * sqrt(T))
d2   = d1 - sigma * sqrt(T)

call = S * N(d1) - K * exp(-r * T) * N(d2)
put  = K * exp(-r * T) * N(-d2) - S * N(-d1)
```

*N(x)* is the probability that a standard normal variable is below *x*. In C++ it's `0.5 * std::erfc(-x / std::sqrt(2.0))`.

Read the call as "what I expect to get, minus what I expect to pay". `N(d2)` is the risk-neutral probability that the option finishes in the money, so the second term is the strike, discounted, times the chance of paying it. The first term is the value of the stock that you'd receive in those cases.

With S = K = 100, r = 5%, sigma = 20% and T = 1:

```text
d1 = 0.35, d2 = 0.15, N(d1) = 0.6368, N(d2) = 0.5596
call = 63.68 - 95.12 * 0.5596 = 10.45        put = 5.57
```

There's a good approximation for an option at the money, when interest is near 0:

```text
price = 0.4 * S * sigma * sqrt(T)
```

For S = 100, sigma = 20% and three months, that's 0.4 x 100 x 0.2 x 0.5 = 4.0. The exact answer is 3.99. This is worth knowing by heart.

## What it assumes

- The price moves in many tiny random steps, with no jumps.
- Volatility is constant and known.
- You can trade at any moment, at no cost.

None of these is true. The formula lasts because everyone understands it, and because it needs only one number that you can't look up: sigma.

## Implied volatility

The market gives you the option's price. So run the formula backwards: which sigma gives that price? That's the **implied volatility**. A higher sigma always gives a higher price, so there's at most one answer. There's no formula for it, so you search, as in [Implied Volatility Solver](/problems/implied-vol).

Traders compare options by implied volatility rather than by price, because it removes the effect of strike and expiry. It's like comparing price per kilogram.

If the model were right, every strike would have the same implied volatility. In practice, a plot against strike is curved or tilted. This is the **smile** or **skew**. For stock indices, low strikes usually have higher implied volatility, because people pay extra for insurance against a crash.

## The Greeks

Each Greek is the change in the option's price as one input changes, with the others held still.

| Greek | Change in price as... | Call | Put |
|---|---|---|---|
| **Delta** | the spot rises by 1 | N(d1), from 0 to 1 | N(d1) - 1, from -1 to 0 |
| **Gamma** | (change in **delta** as the spot rises by 1) | n(d1) / (S sigma sqrt(T)) | the same |
| **Vega** | volatility rises | S n(d1) sqrt(T) | the same |
| **Theta** | time passes | usually negative | usually negative |
| **Rho** | the interest rate rises | positive | negative |

Here *n(x)* is the normal density, `exp(-x*x/2) / sqrt(2*pi)`. The full formulas for the last two, with a sign of +1 for a call and -1 for a put, are:

```text
theta = -S * n(d1) * sigma / (2 * sqrt(T)) - sign * r * K * exp(-r*T) * N(sign * d2)
rho   = sign * K * T * exp(-r*T) * N(sign * d2)
```

For the example above, the call has a delta of 0.64, a gamma of 0.019 and a vega of 37.5. That vega is per 1.00 of volatility, so if volatility rises by one percentage point, the price rises by about 0.375. Theta is -6.4 a year, or about -0.025 per trading day.

## Delta hedging

A delta of 0.64 means that the option moves like 0.64 of a share. If you own the call and short 0.64 of a share, small moves in the stock cancel out. You're **delta neutral**.

It doesn't stay that way. As the stock rises, delta rises too, which is what gamma measures. So you sell a little more stock. When it falls, you buy some back. If you own the option, you're always selling high and buying low, so the hedge makes money from movement:

```text
gain from one move of size dS = 0.5 * gamma * dS^2
```

Nothing is free. The option loses value every day, which is theta. With no interest, the two balance exactly when the stock moves by the amount that the volatility implies. For S = K = 100, sigma = 20% and three months, a typical day's move is 1.26:

```text
gamma gain:  0.5 * 0.0398 * 1.26^2  =  0.032
theta loss:  7.97 / 252             =  0.032
```

So the owner of a hedged option makes money if the stock moves **more** than the implied volatility, and loses if it moves less. An options trader is really buying and selling movement.

## Common mistakes

- **Dividing volatility by 252 to get a daily figure.** It scales with the square root of time.
- **Mixing units.** Sigma is 0.20, not 20. T is in years. Vega may be quoted per point, and theta per day.
- **Computing N(x) as `(1 + erf(x / sqrt(2))) / 2`.** It loses all its digits for very negative x. Use `erfc`.
- **Dividing by zero when T or sigma is 0.** Return the limit instead: `max(S - K * exp(-r * T), 0)` for a call, and `max(K * exp(-r * T) - S, 0)` for a put.
- **Saying that delta is the probability of finishing in the money.** It's close, but that's N(d2). Delta is N(d1).

## In an interview

A developer is usually asked to code the formula, explain implied volatility, or give the sign of each Greek with a reason. Quants get the derivation too. If you're asked for a rough price, use the 0.4 rule and say what you're doing.

A good sentence: "Delta tells me how much stock to hold, gamma tells me how quickly that changes, and theta is the rent I pay for owning the gamma."
