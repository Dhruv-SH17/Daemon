The fastest lock is the one you don't take. A trade can prove that it fires nothing by comparing its price with two numbers: the lowest price in `above_` and the highest in `below_`. They're kept in atomics, written only with the lock held, and read by every trade without it.

**Why it's correct.** Take any `AtOrAbove` alert that was added before the trade began. From the moment `add` returned until the alert leaves, `nearest_.above` is no higher than its price. So a price that reaches the alert can't pass the check. If the alert is being added or cancelled at that very moment, then the trade could have come first or second, and both answers are right.

The two loads don't need to be consistent with each other, because each protects its own side.

**Which memory order?** The slow path takes the mutex, which orders everything it touches, and the fast path reads nothing else. So relaxed would be enough here: if `add` happened before the trade, coherence already rules out reading an older value. Acquire and release cost nothing extra on x86-64, and they're easier to defend.

**Why not `shared_mutex`?** Every reader changes the count inside the lock, so all four cores fight over one cache line. For a section of a few nanoseconds, that costs as much as a mutex or more.

**Details that get asked about**

- `alignas(64)` keeps the two numbers off the mutex's cache line. Without it, each `add` would take the line away from the trade threads.
- `update_nearest` doesn't store a value that hasn't changed, for the same reason.
- With no alerts, the numbers are the most extreme prices. A trade at exactly that price takes the slow path, which is still right.

**Follow-up: many instruments.** Give each one its own `PriceAlerts`, and send all the trades for an instrument to one thread. Then trades for different instruments share nothing.
