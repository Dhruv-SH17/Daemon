For each state that isn't a target, look one step ahead: `E(s) = 1 + sum of p[s][t] × E(t)`. For a target, `E = 0`. Moving the unknowns to one side gives a linear system, `(I - P) E = 1` over the states that aren't targets. Gaussian elimination solves it in `O(n³)`, which is a few million steps for 200 states.

- **Repeating the equation until it settles** also works in principle, but each pass is one step of the chain. If the wait is a million steps, you need many millions of passes, and stopping early gives an answer that looks plausible and is too small.
- **Mind the diagonal.** A state that can stay put has `1 - p[s][s]` on the diagonal, not 1.

The same code finds the **probability** of reaching one end before the other. Drop the 1 on the right, and fix the value at each end to 1 or 0.

**Say it aloud:** "I write one equation for each state by conditioning on the first step, and then it's just a linear system."
