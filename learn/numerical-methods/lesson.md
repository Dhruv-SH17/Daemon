Most prices don't have a formula, and even those that do are computed with numbers that round. Quant developers are asked about this constantly, because a program can be right on paper and wrong in the seventh digit, or suddenly wrong everywhere.

## Numbers that round

A `double` holds about **16 significant digits**. The gaps between neighbouring values grow with the value: near 1 they're about 2 × 10⁻¹⁶, and near 10¹⁶ they're 2. So `1e16 + 1 - 1e16` gives 0.

The worst loss is **cancellation**, which happens when you subtract two nearly equal numbers. The leading digits cancel, and what's left is mostly rounding error.

The smaller root of `x² + 10⁸ x + 1 = 0` in size is very close to `-10⁻⁸`. The school formula gives `-7.45 × 10⁻⁹`, which is 25% out. Rearranged as `-2c / (b + sqrt(b² - 4ac))`, nothing cancels, and the answer is right.

Library functions exist for the common cases: `log1p(x)` for `log(1 + x)` and `expm1(x)` for `exp(x) - 1`, both when `x` is small. For long sums, add small numbers before large ones, or use compensated (Kahan) summation.

Don't compare results with `==`. Use a tolerance that suits the size of the numbers.

## Two kinds of error

| Error | Comes from | With a smaller step |
|---|---|---|
| Truncation | Replacing a limit or a curve with something finite | Shrinks |
| Rounding | Storing 16 digits | Grows |

Numerical derivatives show both. For `exp` at 1, the error is:

| Step h | `(f(x+h) - f(x)) / h` | `(f(x+h) - f(x-h)) / 2h` |
|---|---|---|
| 10⁻¹ | 1 × 10⁻¹ | 5 × 10⁻³ |
| 10⁻³ | 1 × 10⁻³ | 5 × 10⁻⁷ |
| 10⁻⁵ | 1 × 10⁻⁵ | 6 × 10⁻¹¹ |
| 10⁻⁸ | 7 × 10⁻⁹ | 7 × 10⁻⁹ |
| 10⁻¹¹ | 3 × 10⁻⁵ | 1 × 10⁻⁵ |

The **central difference** on the right has an error in proportion to h², not h, for one more call. Both get worse again once rounding takes over. A good step is about 10⁻⁵ times the size of `x` for the central difference, and 10⁻⁸ for the one-sided version.

This is how you get Greeks by "bumping" the inputs. With Monte Carlo, use the **same random numbers** for both prices, or the noise will swamp the difference.

## Finding a root

Implied volatility asks: for which volatility does the formula give this price? That's a root of `f(vol) = price(vol) - target`.

- **Bisection.** Start with an interval whose ends have opposite signs, and halve it. It gains one binary digit each time, and can't fail. From a width of 1, reaching 10⁻⁹ takes 30 steps.
- **Newton's method.** Follow the slope: `x - f(x) / f'(x)`. Near the root, the number of right digits doubles each time. For √2 from 1, the errors are 0.09, 0.002, 2 × 10⁻⁶ and 2 × 10⁻¹².

Newton fails when the slope is close to 0 or the start is poor. The practical answer is to **keep an interval, use Newton when its step lands inside, and bisect when it doesn't**. You'll write that in the drills.

## Integration and simulation

To integrate in one dimension, use a rule on a grid. The trapezium rule has an error in proportion to 1/n², and Simpson's rule 1/n⁴, for smooth functions.

**Monte Carlo** has an error in proportion to 1/√n. To halve it, you need four times as many samples. That's poor in one dimension, but the rate is the same in a hundred, where a grid is hopeless. [Monte Carlo Option Pricer](/problems/monte-carlo) covers ways to cut the noise.

## Grids for differential equations

An option's value follows a differential equation in price and time, which [the next lesson](/learn/stochastic-calculus) derives. **Finite differences** solve it on a grid. The value at expiry is known, so you step backwards to today.

| Method | Each step | Stable | Error |
|---|---|---|---|
| Explicit | A formula for each point | Only if the time step is small enough | dt, dx² |
| Implicit | Solve a system of equations | Always | dt, dx² |
| Crank-Nicolson | Average of the two | Always, but can wobble near a kink | dt², dx² |

**Stable** means that small errors fade instead of growing. With the log of the price as the grid, the explicit method needs roughly `dt <= dx² / vol²`. Halving the price step then means four times as many time steps.

Breaking the limit isn't slightly wrong. In one test with 300 steps in price and a true answer of 10.45, 4,000 steps in time gave 10.448, and 3,000 steps gave a number with 205 digits.

The implicit system is **tridiagonal**, because each point only involves its neighbours. It takes O(n) to solve, not O(n³).

## Which method to choose

| Problem | Usual choice |
|---|---|
| European option, simple model | Formula |
| Early exercise, one or two assets | Grid or tree |
| Many assets, or a payoff that depends on the path | Monte Carlo |
| Early exercise with many assets | Monte Carlo with regression (Longstaff-Schwartz) |

## Common mistakes

- **Making the step as small as possible.** Rounding wins below a certain size.
- **Testing a price against itself.** Compare with a formula, a limit you know, or another method.
- **Running Newton without limits** on its range or number of steps.
- **Trusting one grid.** Double it, and see how much the answer moves.
- **Using `float` for sums and prices.** Seven digits run out quickly.

## In an interview

For any method, say three things: how the error shrinks as you do more work, when it fails, and how you'd check the answer. For example: "Central differences have an error of h², until rounding takes over at about 10⁻⁵. I'd check delta against the formula for a European option first."
