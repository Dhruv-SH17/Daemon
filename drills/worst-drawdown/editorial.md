`np.maximum.accumulate(equity)` is the highest value so far at each position. Dividing gives all the drawdowns at once, and `argmax` finds the first of the largest.

The peak is the highest value **up to the trough**. Searching the whole array for the maximum is the usual mistake: the highest value may come later, which would put the peak after the fall.

It's O(n) time and memory. A loop needs only O(1) memory, and is what you'd write for a live account.

A drawdown is easy to misread. It grows with the length of the series, so two strategies can only be compared over the same period.

Say it aloud: "Running maximum, divide, argmax. Then look for the peak only before the trough."
