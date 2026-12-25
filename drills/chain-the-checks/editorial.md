Each call handles one case and passes the other through untouched:

| Call | Runs on | Your function returns |
|---|---|---|
| `and_then` | a value | an `expected` |
| `transform` | a value | a plain value, which gets wrapped |
| `or_else` | an error | an `expected` |

The retry belongs next to `send`. An `or_else` at the end of the whole chain would also catch a `venue_busy` from an earlier step, and it no longer has the order.

After `check`, the order is still needed, but `check` returns nothing on success. Nesting `check(order).and_then(...)` inside the lambda keeps `order` in scope.

Chains aren't always clearer. With several values to carry from step to step, plain early returns read better: `if (!r) return std::unexpected(r.error());`.

**Say it aloud:** "`and_then` when the next step can fail, `transform` when it can't."
