Compute `sd = sigma * sqrt(T)` once. It appears everywhere, and it's the only thing that can make the formula divide by zero.

`0.5 * (1 + erf(x / sqrt(2)))` is the version most people remember. For large negative `x`, `erf` is almost -1, and adding 1 cancels nearly every correct digit. By about `x = -9` the result is exactly 0. `erfc` computes the small number directly.

With `sigma` at 0 and the spot exactly at the discounted strike, a plain division gives 0/0, which is NaN. A NaN price then spreads through everything it touches, and every comparison with it is false. So it's worth one `if`.

**Say it aloud:** "The call is the stock you expect to receive minus the strike you expect to pay, each weighted by a probability. N(d2) is the riskless-world probability of exercise."
