The reader's three steps are the heart of it: **load, announce, check again.**

Without the last step, this can happen: the reader loads A, the writer swaps in B, scans the slots, finds nothing and frees A, and then the reader announces A and uses freed memory. If the second load still returns A, then the announcement was visible before A was replaced, so the writer's scan, which comes after the replacement, must see it.

"Announce, then load" and "replace, then scan" are both a store followed by a load of a different variable. That's the store-buffering pattern, so the announcement, the second load, the exchange and the scan are all `seq_cst`. ThreadSanitizer can't tell you if you weaken them, so you have to know why.

In `release`, the store must be at least `release`, so that the reader's last access happens before the `delete`.

The cost is one expensive store for each `acquire`. In return, memory is bounded: with R readers, at most R objects can be waiting. Epochs and RCU make the reader cheaper, but one stuck reader then holds up all freeing.

C++26 adds `std::hazard_pointer`.

**Say it aloud:** "Publish the hazard, then re-check the source. If it hasn't changed, the writer can't have missed my announcement."
