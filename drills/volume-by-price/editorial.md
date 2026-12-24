`np.unique(price, return_inverse=True)` gives the sorted prices, and the position of each trade's price among them. What's left is adding up by position.

- **`volumes[where] += size` is wrong.** NumPy reads all the old values, adds, and writes them back. When a position is repeated, only one of the additions survives. Nothing warns you. `np.add.at` applies them one by one.
- **`np.bincount(where, weights=size)` adds up in `float64`,** so totals above 2^53 aren't exact. For smaller ones it's fine, and fast.

Sorting by price and then using `np.add.reduceat` at the start of each group works as well.

The cost is O(n log n) in the worst case, for the sort inside `np.unique`. In pandas, it's `size.groupby(price).sum()`.

Say it aloud: "Repeated indexes in `+=` lose updates, so I'd use `np.add.at`, or `bincount` if floats are exact enough."
