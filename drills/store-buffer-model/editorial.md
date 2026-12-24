Three rules make up almost all of the x86-64 model, which is called **total store order** (TSO):

- Stores leave the buffer oldest first, so other cores see them in program order.
- A core sees its own stores early, through **store-to-load forwarding**.
- A `lock`-prefixed instruction, `xchg` or `mfence` waits for the buffer to drain.

That explains the only reordering TSO allows: a store followed by a load from a **different** address. The store waits in the buffer while the load goes ahead. In the last test, plain stores allow both cores to read 0. Replacing each store with `exchange` makes that impossible, whichever way the steps interleave. That's why GCC compiles a `seq_cst` store to `xchg`.

ARM is weaker. Stores to different addresses can also become visible out of order, so this model isn't enough there.

**Say it aloud:** "On x86-64, the only visible reordering is a later load passing an earlier store, because the store is still in the store buffer."
