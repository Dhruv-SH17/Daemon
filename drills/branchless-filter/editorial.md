Always write, and move the output position by 0 or 1. An unwanted value is overwritten by the next one, or left after the end. `kept` is never larger than the number of values already read, so the extra write always stays inside `out`.

The loop now has only one branch, the loop condition, which is almost always predicted correctly. Its speed doesn't depend on the data.

It isn't always the winner. If 99% of values pass, or 1% do, a branch is nearly free, and the branchless version pays for a store every time. The gain comes when the outcome is hard to guess.

The same trick writes the partition step of quicksort, and the SIMD version of this loop is how column databases filter.

**Say it aloud:** "I'm turning a control dependency into a data dependency. That costs an extra store, but there's nothing left to mispredict."
