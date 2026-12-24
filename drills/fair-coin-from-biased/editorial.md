**The coin.** Flip twice. "True then false" has probability `p(1 - p)`, and "false then true" has `(1 - p)p`. They're equal whatever `p` is, so return the first flip of an unequal pair, and start again if the two match. A pair differs with probability `2p(1 - p)`, so it takes `1 / (2p(1 - p))` pairs on average, or `1 / (p(1 - p))` flips. This is von Neumann's method.

**The die.** `k` flips make a number that is uniform below `2^k`. If it's in range, use it. Otherwise throw it away and start again. More than half of the results are in range, so fewer than two rounds are needed on average. For six sides, that's `3 × 8/6 = 4` flips.

Both are **rejection sampling**: keep only the outcomes that are equally likely, and repeat the rest. Using `value % sides` instead gives some sides an extra chance. No fixed number of flips can ever work for six sides, because `2^k` isn't a multiple of 6.

**Say it aloud:** "I only accept outcomes that are equally likely, and I retry on everything else, so what's left is uniform."
