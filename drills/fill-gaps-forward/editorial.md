Work out positions first, and values last. Write each present value's index, and 0 for the missing ones. The running maximum of that is the position of the latest value, since positions only grow. One lookup with `x[last]` then fills everything, and `position - last` is the age.

Before the first value, `last` is 0. That's safe, because `x[0]` is NaN whenever that happens.

`np.maximum.accumulate` works for any "latest so far" question: the last trade, the last change of sign, the start of the current run. In pandas this drill is `Series.ffill(limit=limit)`.

It's O(n) time and memory.

Say it aloud: "A running maximum over positions finds the latest valid one, and then it's a single lookup."
