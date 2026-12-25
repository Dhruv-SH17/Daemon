Ordinary calculus is about smooth curves. Prices aren't smooth, so it gives wrong answers for them, by an amount you can calculate. For a developer role, you need to know what Brownian motion is, use Itô's lemma on a simple function, and explain where Black-Scholes comes from. This lesson covers that much, and no more.

It builds on [random walks](/learn/random-walks-and-markov-chains) and [Black-Scholes and the Greeks](/learn/black-scholes-and-greeks).

## Brownian motion

Take a random walk and make its steps smaller and more frequent. In the limit you get **Brownian motion**, `W(t)`:

- `W(0) = 0`
- Changes over separate periods are independent.
- The change over a time `t` is normal, with mean 0 and **variance t**.
- The path is continuous.

So the standard deviation over a time `t` is `√t`. A move over a tiny time `dt` has size `√dt`, which is much larger than `dt`. With `dt = 0.0001`, it's 0.01.

Two results to know: the covariance of `W(s)` and `W(t)` is the smaller of `s` and `t`, and `W(t)² - t` has mean 0.

## Why ordinary calculus fails

Cut one unit of time into n steps, and look at the sizes of the moves. Each row is one simulated path:

| Steps | Sum of the moves' sizes | Sum of their squares |
|---|---|---|
| 100 | 7.4 | 0.97 |
| 10,000 | 79 | 0.98 |
| 1,000,000 | 796 | 0.998 |

The path has infinite length. But the sum of the squares settles at 1, the time that has passed. This is written

```
(dW)² = dt
```

For a smooth curve, the squares vanish as the steps shrink, so ordinary calculus drops them. Here they add up to something, and must be kept.

## Itô's lemma

Suppose that `X` follows `dX = a dt + b dW`: a **drift** `a` and a random part of size `b`. How does a function `f(X, t)` move? Write out its Taylor series to second order, use `(dW)² = dt`, and drop anything smaller than `dt`:

```
df = (∂f/∂t + a ∂f/∂x + ½ b² ∂²f/∂x²) dt + b ∂f/∂x dW
```

The new term is `½ b² f''`. It says that randomness and curvature together create drift. For a function that curves upwards, moves up gain more than moves down lose.

**Example: W².** Here `a = 0`, `b = 1` and `f = x²`, so `f' = 2x` and `f'' = 2`:

```
d(W²) = 1 dt + 2W dW
```

The `dW` part has mean 0, so the mean of `W²` grows by 1 for each unit of time. That matches its variance.

## The stock price

The usual model is **geometric Brownian motion**, in which percentage changes have a constant drift and volatility:

```
dS = μ S dt + σ S dW
```

Apply Itô's lemma to `f = log S`, with `f' = 1/S` and `f'' = -1/S²`:

```
d(log S) = (μ - ½σ²) dt + σ dW
```

Everything on the right is constant, so you can add it up:

```
S(t) = S(0) * exp((μ - ½σ²) t + σ W(t))
```

This is the most common stochastic calculus question in interviews. **The `-½σ²` is where people slip.** The mean price grows at the rate μ, but the median only at `μ - ½σ²`, because a few very large outcomes pull the mean up.

A feel for it: gain 10%, then lose 10%, and you have 99% of what you started with. The average return is 0, but the money shrank by about `½ × 0.1²` for each period.

## Where Black-Scholes comes from

Let `V(S, t)` be an option's value. By Itô's lemma:

```
dV = (∂V/∂t + μS ∂V/∂S + ½σ²S² ∂²V/∂S²) dt + σS ∂V/∂S dW
```

1. **Hedge.** Hold the option, and sell `Δ = ∂V/∂S` shares. The `dW` parts cancel exactly, and so do the parts with μ.
2. **What's left has no risk** over the next instant. It changes by `(∂V/∂t + ½σ²S² ∂²V/∂S²) dt`.
3. **No free money.** A position with no risk must earn the risk-free rate `r` on its value, `V - ΔS`.

Set the two equal and rearrange:

```
∂V/∂t + ½σ²S² ∂²V/∂S² + rS ∂V/∂S - rV = 0
```

That's the **Black-Scholes equation**. In Greeks, with no interest: `theta = -½σ²S² × gamma`. The time value you lose each day pays for the gains from curvature.

The drift μ has gone. Two people who disagree on where the stock is heading must still agree on the option's price, because they can both hedge it.

## Risk-neutral pricing

Since μ doesn't matter, you can choose whichever is most convenient. Choose `r`. Every asset then grows at the risk-free rate on average, and

```
price = exp(-r T) * average payoff, with drift r
```

This is what lets you price by Monte Carlo. The probabilities aren't a forecast. They're the ones that make prices consistent with hedging.

A **martingale** is a process whose best forecast is its current value: a fair game. `W` is one, and so is `W² - t`. Under risk-neutral pricing, so is every discounted price.

## Where the model breaks

- **Volatility isn't constant.** Options with different strikes imply different ones, which is the volatility smile.
- **Prices jump,** and you can't hedge a jump by trading continuously.
- **Hedging costs money,** and happens at intervals.

## Common mistakes

- **Forgetting `-½σ²`** when simulating or taking logs.
- **Scaling noise by `dt`** instead of `√dt`.
- **Using the real drift** to price an option.
- **Treating `W(1)` and `W(2)` as independent.** Only the changes are.

## In an interview

Be able to do three things on a whiteboard: use Itô's lemma on `W²`, solve for `S(t)`, and give the hedging argument in words. For the last: "I hold the option and short delta shares. That removes the randomness, so the position must earn the risk-free rate. The drift cancels, so the option's price doesn't depend on it."
