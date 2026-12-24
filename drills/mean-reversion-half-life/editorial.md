Regress each value on the one before. With both slices centred, the slope is `sum(d * after) / sum(d * d)`. Centring first also keeps the precision when a small spread sits on a large level.

The other two results come from the model:

- The mean maps to itself: `m = c + phi * m`, so `m = c / (1 - phi)`.
- A distance shrinks by `phi` each step. So `phi ** h = 0.5`, and `h = ln(0.5) / ln(phi)`.

You'll also see the regression written as the *change* on the level, with slope `b = phi - 1` and half-life `-ln(2) / b`. That's the continuous-time approximation. It's close when `phi` is near 1. At `phi = 0.5` it gives 1.39 steps rather than 1.

**Don't forget the intercept.** Without it, the model returns to zero, so any spread with another average looks as if it hardly reverts at all.

**A half-life isn't evidence.** On 250 steps of a pure random walk, this fit gives a `phi` below 1 about 96% of the time, with a typical half-life of 40 steps. Test for a random walk first, with the Dickey-Fuller critical values.

**Say it aloud:** "The half-life tells me the holding period, so it tells me whether the edge per day can pay for the trading costs."
