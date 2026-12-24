The gate must hold in the **worst case**, not the current one. Fills arrive later, so checking only the position lets a burst of orders through before the first fill comes back. That's how a runaway strategy gets past a naive check.

Keep the position, the open buys and the open sells as three numbers. For a buy, test `position + open_buys + quantity <= max`. For a sell, test `position - open_sells - quantity >= -max`. A fill moves quantity from open to position, so the worst case on that side stays the same. A cancel reduces it.

The two sides are separate on purpose. Netting open buys against open sells would assume that both fill, and the market won't promise that.

Do the check and the reservation as one step. If two threads can check at the same time, both can pass and break the limit together. The usual answer is one thread per account.

In production, replace the hash map with a pre-allocated table indexed by order id. The checks themselves are a handful of comparisons.
