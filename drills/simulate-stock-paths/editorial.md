By Itô's lemma, the log of the price moves by `(drift - vol²/2) dt + vol dW`. Both are constant, so the steps simply add up, and the result is exact however large they are.

- **Without `- vol²/2`,** the average final price is too high by a factor of `exp(vol² * years / 2)`. That's 2% for a volatility of 20% over a year, and 8% for 40%.
- **The random part scales with `sqrt(dt)`,** because variances add up, not standard deviations. With `dt`, the noise vanishes as you add steps.
- **`S * (1 + drift * dt + vol * sqrt(dt) * z)`** is Euler's method. It has an error that shrinks with the step, and can even go negative. You need it when the volatility isn't constant.

To check a simulation, compare the mean of the final price with `spot * exp(drift * years)`.

**Say it aloud:** "The mean grows at the drift, but the median grows at the drift minus half the variance."
