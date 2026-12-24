The line needs four numbers: the two means, `Sxx` and `Sxy`. Each can be updated in constant time when a point enters or leaves, so `update` is one removal and one addition, plus a `deque` that remembers which point leaves next.

**Why not the raw sums?** The textbook version keeps the sums of `x`, `y`, `x²` and `xy`, then computes `n × sum(xy) - sum(x) × sum(y)`. With prices near 50,000, it subtracts two numbers of about 10¹⁵ or more to find a much smaller one, and rounding eats the answer. Distances from the current mean stay small, so little is lost. It's the same idea as in [Running Statistics](/problems/running-stats).

**Follow-ups**

- **Does the error build up?** Slowly, since each update rounds a little. It's worse after a bad tick: after a value of 1e9 enters and leaves a window of 1,000, a slope that should be exactly 1 comes out as 0.84. Recompute the sums from the deque every `window` updates. The average cost for each update is still constant.
- **What about old points fading away instead of dropping out?** Multiply the sums by a decay, such as 0.99, before you add each point. Then you don't need to store the points at all.
- **What about several regressors?** Keep the matrix `X'X` and solve in O(k³), or update its inverse in O(k²) for each point with the Sherman-Morrison formula.

**Say it aloud:** "A regression line only needs the means and two centred sums, and I can add or remove a point from those in constant time."
