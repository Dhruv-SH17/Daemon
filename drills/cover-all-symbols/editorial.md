Grow the window on the right until nothing is missing. Then shrink from the left while it still covers the basket, recording the length each time.

The trick is to keep "is it covered?" as a single number. `need[s]` says how many more of `s` are wanted, and it goes negative when there are spares. `missing` only changes when a count crosses zero, so each step is O(1). Checking the whole map at every step also gives the right answer, but costs O(basket) each time.

Using `<` when comparing lengths keeps the earliest of equal stretches.

**Complexity:** O(tape + basket) expected.

**Say it aloud:** "I keep one counter for the total still missing, so checking the window is constant time."
