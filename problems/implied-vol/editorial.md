## Approach

The Black-Scholes price rises strictly with volatility, from the lower no-arbitrage bound at 0 towards the upper bound at infinity. So a price strictly between the bounds has exactly one answer. The steps are:

1. Reject prices outside the bounds. Written as `!(price > lower && price < upper)`, the check also rejects NaN.
2. Reject prices above the model price at a volatility of 5.
3. Keep a bracket `[lo, hi]` around the answer, and shrink it after every evaluation.
4. Take a Newton step if it lands inside the bracket. Otherwise bisect.

## Why Newton's method needs a safeguard

Newton's step is `error / vega`. Take a call with S = 100, K = 200, T = 0.1 and a true volatility of 1.0. From a first guess of 0.2, `d1` is about -11 and vega is around 1e-25. The step is then astronomically large, and the next evaluation returns infinity or NaN.

The bracket gives a guarantee: the answer never leaves it, and a bad step becomes a bisection step. Near the answer, Newton takes over and roughly doubles the number of correct digits at each step.

`if (!(next > lo && next < hi))` handles a zero vega without a special case. Dividing by it gives infinity or NaN, and both fail the comparison.

## The first guess

As a function of volatility, vega peaks at `sqrt(2 * |log(S / K) + r * T| / T)`. The price curve is convex below that point and concave above it. Newton's method started there moves steadily towards the answer without overshooting, a result due to Manaster and Koehler. At the money the formula gives 0, where the model divides by zero, so the solution sets a floor of 10%. The bracket covers any case where the floor or the cap spoils the guarantee.

## What accuracy is possible

An error `e` in the price becomes an error of about `e / vega` in the volatility. When vega is 1e-8, a price rounded to 1e-14 can only give a volatility to about 1e-6. That's a property of the problem, not of the solver. It's why the description only asks for an accurate volatility when vega is at least 0.01.

For deep in-the-money options, the price is mostly intrinsic value (what the option would pay if exercised now), and the part that depends on volatility loses digits. Production systems usually solve using the out-of-the-money option with the same strike, converting the price by put-call parity: `C - P = S - K * exp(-r * T)`.

Use `erfc` for the normal distribution. In the lower tail, `0.5 * (1 + erf(x / sqrt(2)))` subtracts two nearly equal numbers and returns 0 for `x` below about -8.3.

## Complexity

On typical inputs the solver needs 3 to 6 evaluations, against 33 to 37 for bisection. Extreme inputs can take about 20. Each evaluation costs a logarithm, two `erfc` calls and an exponential. The logarithm, square root and discount factor don't depend on the volatility, so you could compute them once.

## Follow-up questions

- **How would you make it faster?** Start from the previous solution for the same option, as quotes move little between ticks. You can also use a third-order method such as Halley's, since the second derivative is cheap once you have vega. Peter Jäckel's "Let's Be Rational" reaches close to machine precision in two iterations.
- **What if the option is American?** There's no closed form, so each evaluation is a tree or finite-difference solve. Vega is then expensive, and Brent's method, which needs no derivative, is a good choice.
- **What changes with dividends?** With a continuous yield `q`, replace `S` by `S * exp(-q * T)` in the price and in the bounds. With a forward price, you can work with `F` and the discount factor directly, which is known as Black-76.
- **Why return `optional` and not NaN or 0?** The caller has to handle the missing case. A NaN spreads silently through sums, and a 0 looks like a real volatility.
- **Would you trust a volatility computed from the last traded price?** Not without care. The trade may be older than the current spot. The mid of a live bid and ask is usually better, and solving for both sides shows how uncertain the volatility is.
