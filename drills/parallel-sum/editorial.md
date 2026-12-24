The threads share only things that nobody writes, and each writes only to its own element of `results`. Different elements of a vector are different objects, so that isn't a data race. `join` does the rest: everything a thread did happens before `join` returns.

Two details show experience:

- Each thread adds into a **local** variable and writes to `results` once. Adding straight into `results[t]` would be correct, but neighbouring elements share a cache line, so the cores would fight over it.
- Start all the threads, then join them all. Joining inside the first loop runs them one after another.

`n * t / threads` splits the range evenly with no special case for the remainder. It could overflow for an enormous `n`, which is worth mentioning.

**Say it aloud:** "The best way to synchronise is not to share. Each thread owns its range and its result, and `join` gives me the happens-before edge I need to read them."
