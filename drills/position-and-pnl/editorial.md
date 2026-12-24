There are four cases: add, reduce, close exactly and flip. The last three share one calculation, on the smaller of the fill and the open position.

There's a check that needs no average price at all. Total P&L must equal the cash received minus the cash paid, plus the position valued at the mark. The tests use it, and so should you in production, as an independent reconciliation.

`unrealised` needs no test for the side: a negative quantity times `mark - average` already has the right sign.

Firms can use other conventions, such as matching the oldest units first (FIFO). Those move P&L between realised and unrealised, but never change the total.

**Say it aloud:** "Total P&L is cash plus position times mark. Realised and unrealised is only a way to split it."
