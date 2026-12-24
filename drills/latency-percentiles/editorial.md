Work out the **rank** first: `ceil(n * permille / 1000)`, counting from 1. In integers that's `(n * permille + 999) / 1000`. Then subtract 1 for the index.

Two mistakes are common. Indexing with `n * permille / 1000` skips the "minus 1", so p99 of 100 samples returns the maximum. Using `double` looks harmless, but `0.07 * 100` is slightly more than 7, and rounding that up gives 8.

Sorting costs O(n log n). If you only need one percentile, `std::nth_element` finds it in O(n) on average.

**Say it aloud:** "I'm using nearest rank, so the answer is always a latency that really happened."
