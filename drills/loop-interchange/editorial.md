Swap the two loops, so that the inner one walks along a row. Each 64-byte line then supplies 16 values, and the prefetcher sees a simple forward stream. Because the columns are now all in progress at once, the totals live in `out`, which has to be cleared first.

The work is the same: `rows * cols` additions. Only the order of the memory accesses has changed.

**Say it aloud:** "The matrix is row-major, so I want the inner loop to go along a row. I'll keep one running total per column."
