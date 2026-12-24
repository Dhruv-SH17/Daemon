## Sampling

Make a table of every grid time with every symbol, and look up all the prices with a single `merge_asof`. `tolerance` handles the age, and includes a tick that's exactly that old. The result has the grid times in order, with the symbols in order inside each, so a `reshape` turns it into a matrix.

## Correlating

Each pair has its own set of times, so there's no single mean for a symbol. Loops over 45,000 pairs are slow in Python, but every sum you need is a matrix product. With `M` for present or not, and `X` with 0 for missing:

| Product | Entry [i, j] |
|---|---|
| `M.T @ M` | How many times both have |
| `X.T @ M` | The sum of `i`, over the times that `j` has too |
| `(X * X).T @ M` | The sum of squares of `i`, over the same times |
| `X.T @ X` | The sum of `i * j` |

The usual formula then gives all the pairs at once.

Subtracting `total² / n` from the squares can lose accuracy, as in [Rolling Statistics Without a Loop](/problems/rolling-window-statistics). It's safe here, because returns are small and centred near 0 already. It wouldn't be with prices.

`DataFrame.corr(min_periods=min_overlap)` computes the same thing pair by pair, in compiled code. It's the right choice at work. Knowing the matrix form lets you do the same with weights, or on a GPU.

## Things to know about the result

- **It may not be a valid correlation matrix.** With different times for each pair, the matrix can have negative eigenvalues. Some portfolio would then have a negative variance, and an optimiser will find it. Repair it by shrinking it towards a simpler matrix, or by raising the negative eigenvalues to 0.
- **The Epps effect.** Correlations measured over shorter times look smaller, as one symbol often hasn't reacted yet. A grid of one second can hide a relationship that's clear at five minutes.
- **It's noisy.** With `n` returns, the error of a correlation near 0 is about `1 / sqrt(n)`. That's 0.1 for 100 returns.

## Complexity

O(T log T) to sort `T` ticks, and O(grid * symbols²) for the products.

## Follow-up questions

- **How would you avoid the grid?** The Hayashi-Yoshida estimator adds up the products of all pairs of returns whose times overlap, so nothing is resampled.
- **Why not carry prices forward without a limit?** Each old price gives returns of 0, then one big return at the wrong time. Both pull the correlation towards 0.
- **How do you update it live?** Keep the four matrices with exponential decay, and add each new row of returns. That's O(symbols²) for each grid time.
