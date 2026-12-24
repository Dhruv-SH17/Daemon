Backtracking builds an answer one choice at a time: **choose, explore, undo**. The undo is what lets every branch share one vector.

Two details do the real work:

- **No duplicates.** Passing `i` down means that later lots are never smaller than earlier ones, so each split has only one possible order. Passing `i + 1` would use each size at most once. Starting from 0 would list every ordering.
- **Pruning.** With the sizes sorted, the first one that's too large ends the loop, because the rest are too large as well.

Sorting also makes the splits come out in lexicographic order.

**Complexity:** exponential in general, since the output itself can be. Say this, then say how you prune.

If you only need the **number** of splits, don't list them. That's a dynamic programme.
