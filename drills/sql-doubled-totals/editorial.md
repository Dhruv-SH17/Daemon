Joining an order to 2 fills gives 2 rows. Joining those to 2 fees gives 4. Every fill is now counted once for each fee, and every fee once for each fill. This is called **fan-out**.

The fix is to add up each detail table **before** joining, so that each order matches at most one row on each side.

`sum(DISTINCT e.amount)` looks like a fix, and passes on an example where all the fees differ. It then loses a real fee whenever two are for the same amount.

To check for fan-out, count the rows before and after each join. If the count grows, and you're about to add something up, stop.

**Say it aloud:** "What does one row mean after this join?"
