**`with_bid_above`** captured `limit` by reference. The parameter dies when the function returns, but the lambda runs later. Capture it by value.

**`symbols_by_spread`** piped a local vector. For a named object (an lvalue), a pipeline stores a `ref_view`, which is only a pointer. For `std::move(sorted)`, it stores an `owning_view`, which holds the vector itself, so the view carries its data with it. Such a view can be moved, but not copied.

`spreads` was fine: it refers to `quotes_`, which belongs to the board, and its lambda captures nothing.

AddressSanitizer reports both. Without it, the old stack memory often still holds the right values in a small test, so the test passes.

**Say it aloud:** "Before I return a view, I check two things: who owns the range, and what the lambdas captured."
