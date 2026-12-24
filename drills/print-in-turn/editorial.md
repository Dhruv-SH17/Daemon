One integer says whose turn it is, and each thread waits until it equals its own id.

`notify_all` is needed because every thread waits on the same condition variable with a **different** predicate. `notify_one` may wake a thread whose turn it isn't. That thread goes back to sleep, and the right one is never woken. With two threads `notify_one` happens to work, so the bug appears only when someone adds a third.

Waking everyone costs more as `n` grows. One condition variable per thread fixes that: notify only `changed_[turn_]`. That's a good follow-up to offer.

Holding the lock while `f` runs is fine here, since nobody else could do anything anyway.

LeetCode 1114, 1115 and 1116 are all variations on this.

**Say it aloud:** "The threads wait for different conditions on one condition variable, so I must use `notify_all`, or give each thread its own."
