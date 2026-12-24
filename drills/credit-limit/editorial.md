Decide, then attempt. The compare-exchange succeeds only if the number you based the decision on is still the current one.

The tempting alternative is `fetch_sub`, then adding it back if the result went negative. It's wrong here. While a large request is being undone, the balance is too low, so a small request that should fit gets refused. In trading, that's an order rejected for no reason.

It's a real trade-off, though. `fetch_sub` always finishes in one step, so it's **wait-free** where the hardware has such an instruction. The loop is only **lock-free**: a thread can retry for as long as others keep succeeding. `release` can't fail, so it uses `fetch_add` and is wait-free on x86-64.

**Say it aloud:** "`fetch_sub` is wait-free, but it exposes an intermediate state that breaks the invariant. The compare-exchange loop never does."
