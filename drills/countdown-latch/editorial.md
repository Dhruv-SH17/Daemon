The predicate `count_ == 0` handles both cases: a thread that waits early sleeps, and one that waits late returns at once. Notifications aren't stored, so a `wait` without a predicate would hang when it arrives late.

`notify_all` matters because one event releases everyone. `notify_one` would leave the other waiters asleep for ever.

There's one more subtle point. If `count_down` unlocked first and notified afterwards, a waiter could return in between and destroy the latch. The `notify_all` would then use a dead condition variable. Notifying while holding the lock avoids that.

A **barrier** is the reusable version. It resets itself for the next round, which is harder than it sounds. C++20 has `std::latch` and `std::barrier`.

**Say it aloud:** "A latch opens once and stays open. A barrier closes again behind each group."
