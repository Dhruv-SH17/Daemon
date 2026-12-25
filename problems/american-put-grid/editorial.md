## Approach

1. **Lay out the grid.** Use equal steps in the log of the price, from far below the strike to far above. The coefficients are then the same everywhere.
2. **Start at expiry,** where the value is the payoff.
3. **Step back.** Replace the derivatives with differences between neighbours. At the two ends, use what's known: deep in the money, a put is worth `strike * exp(-rate * t) - spot`, or `strike - spot` if American. Far above the strike, it's worth 0.
4. **For the American put,** raise any value below `strike - spot` to that amount after each step.
5. **Read off** each spot by interpolation.

## Explicit or implicit

An **explicit** step works out each new value from three old ones. It's easy to write, but only stable if

```
dt <= dx² / vol²
```

With 600 points, that's up to about 4,000 steps in time, and doubling the points makes it four times as many. Break the limit and errors grow at every step, until the prices have hundreds of digits.

An **implicit** step uses the new values on the right-hand side, so all of them must be solved for together. It's stable for any `dt`, which leaves you free to choose it for accuracy.

The matrix is tridiagonal, so in C++ you'd use an O(n) solver. In Python that loop is slow. Since the matrix never changes, the reference inverts it once, and each step is a matrix times a vector in compiled code. This is a rare case where an inverse is reasonable: the matrix is small, well behaved and used a thousand times.

## Accuracy

The error is roughly proportional to `dx²` and to `dt`. **Crank-Nicolson** averages the explicit and implicit steps, which improves `dt` to `dt²`. But the kink in the payoff makes it wobble near the strike, so people start with a few implicit steps.

Raising the values after the solve is also an approximation, since the holder can then exercise only at the grid's times. Solving with the limit in place is better, and the Brennan-Schwartz algorithm does that for a put.

## Checking it

- The European price must match the formula. Test this first.
- The American price is never below the European one, nor below `strike - spot`.
- With a rate of 0, the two are equal, because there's nothing to gain by taking the strike early.
- Double the grid both ways. If the price moves by more than your tolerance, the grid is too coarse.

## Follow-up questions

- **Why is an American call without dividends worth the same as a European one?** Exercising early gives up the time value and pays the strike sooner, for nothing in return.
- **How would you get the Greeks?** Delta and gamma are differences between neighbours on the final grid, so they're almost free. Vega needs a second run.
- **When would you use Monte Carlo instead?** With three or more assets. A grid with 100 points in each of 5 dimensions has 10 billion points.
