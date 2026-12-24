Wealth is multiplied by `1 + f × x` each time, so after many bets it's a product. The logarithm turns the product into a sum, and the average of that sum decides where you end up. So maximise `sum of p × ln(1 + f × x)`.

Its slope is `sum of p × x / (1 + f × x)`. Every term falls as `f` rises, so growth has a single peak, and bisection on the slope finds it:

- At `f = 0`, the slope is the plain expected profit. If it isn't positive, the best bet is nothing.
- If the slope is still positive near 1, the answer is capped at 1.

For two outcomes, a win at odds of `b` or the loss of the whole stake, solving `slope = 0` gives the formula `(b × p - q) / b`. That formula is wrong as soon as you can lose only part of the stake, or there are more outcomes, which is why the general version is worth having.

**Follow-up:** why do people bet less than Kelly? The growth curve is flat near its peak but falls quickly beyond it, and your estimate of `p` is uncertain. Half the Kelly bet keeps about three quarters of the growth.

**Say it aloud:** "I'm maximising expected log wealth, not expected wealth, because bets compound."
