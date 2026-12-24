Let `best[q]` be the fewest orders that make `q`. The last order has some size `s`, and what's left is `best[q - s]`. Try every size:

`best[q] = 1 + min over s of best[q - s]`

Fill the table from 0 upwards, so that every smaller answer is ready.

Taking the largest size first works for many real sets, such as {1, 5, 10}, which is why the mistake is easy to make. With {1, 3, 4} and 6 it gives 4 + 1 + 1.

The sentinel is `qty + 1`, not `INT_MAX`, because `INT_MAX + 1` overflows.

**Complexity:** O(sizes x qty) time and O(qty) space. To return the orders themselves, store which size gave each minimum, and walk back from `qty`.
