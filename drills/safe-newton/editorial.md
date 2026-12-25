Newton's method doubles the number of right digits at each step once it's close, and can fly off when it isn't. Bisection gains one binary digit each time, whatever the function. Keeping an interval gives you both.

There are three ways for plain Newton to fail, and each needs an answer:

- **A slope of 0** divides by zero. Bisect instead.
- **A step out of the interval.** Bisect instead.
- **Tiny or bouncing steps** that stay inside but don't converge. If a step isn't at least half the size of the last one, bisect. This is what bounds the number of calls.

This matters for implied volatility. Far from the money, vega is almost 0, so a Newton step from a poor start can land on a negative volatility.

SciPy's `brentq` has the same safety and needs no derivative. In practice, use that unless you've a reason not to.

**Say it aloud:** "I'd bracket the root first, then use Newton inside the bracket and fall back to bisection."
