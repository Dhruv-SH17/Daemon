Walk both lists together, like the merge step of a merge sort. Move the quote index past every quote whose time is less than or equal to the trade's. The quote just before the index is the answer. Neither index goes back, so it's O(n + m).

A binary search for each trade, with `std::upper_bound` minus one, costs O(n log m). It's better when there are few trades and very many quotes.

Using `<` would drop quotes with the same timestamp. Looking at a **later** quote would be worse: that's look-ahead bias, which makes a backtest look better than it is.

kdb+ calls this query `aj`, and pandas calls it `merge_asof`.
