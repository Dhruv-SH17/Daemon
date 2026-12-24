Sort by time, look back one row **within each symbol**, then put the results in the original order.

- `df["price"].pct_change()` on its own compares the first row of one symbol with the last row of another. A table sorted by symbol hides this well: only one return for each symbol is wrong, and it's huge.
- The sort must be **stable**, so that rows with equal times stay in order.
- Assigning a Series lines it up by index, which goes wrong here because labels repeat. Resetting the index gives each row a unique number. `sort_index` then brings the rows back, and `to_numpy` leaves the labels out of the last step.

The cost is O(n log n), for the sort.

Say it aloud: "Any shift, difference or rolling window on a long table needs a `groupby` first."
