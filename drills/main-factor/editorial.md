Among all portfolios whose squared weights add up to 1, this one has the most variance. That variance is the largest eigenvalue.

- Eigenvectors are in the **columns** of `vectors`, so take `vectors[:, -1]`. `vectors[-1]` is a row, and gives numbers that look fine and mean nothing.
- `eigh` uses the symmetry. It's faster than `eig`, always gives real numbers, and sorts them. `eig` promises no order.
- `np.cov` subtracts each column's mean. Without that, a steady drift looks like a factor.
- The sign is arbitrary, and can flip from one day to the next as data changes. Fix it by a rule, or a strategy built on it will flip too.

For stock returns, this factor is usually close to "the whole market", with all weights positive.
