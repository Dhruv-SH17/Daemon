Fill the last position with any of the `n` elements, the one before it with any of the remaining `n - 1`, and so on. That's `n × (n - 1) × ... × 1 = n!` equally likely sequences of choices, and each gives a different order.

**The famous bug** is to swap every position with `below(n)`. That makes `n^n` equally likely sequences. For `n = 3` there are 27, which can't be shared equally among 6 orders. The other slip, `below(i - 1)`, never lets an element stay where it is. For three elements it can only produce 2 of the 6 orders.

A follow-up is how to get a fair `below(n)` from random bits. Taking `random_bits % n` slightly favours small numbers unless `n` divides the range. The fix is to throw away values from the uneven part at the top and try again.

**Say it aloud:** "The number of outcomes of my random choices has to be a multiple of n factorial, and here it's exactly n factorial."
