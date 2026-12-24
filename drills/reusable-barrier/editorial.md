The obvious version waits for `arrived_ == n_`. But someone has to set `arrived_` back to 0 for the next round, and then a thread that hasn't woken yet finds the condition false and goes back to sleep. It has missed its own release.

The fix is a **round number**, often called a generation. Each thread remembers the round that it arrived in and waits for the number to change. That condition can't become false again before the thread has seen it, because the next round can't finish without this thread.

The general lesson: wait for something that **stays** true. If a condition can be true for a moment and then false again, a sleeper can miss it.

`std::barrier` does the same job, and can run a function at the end of each round.

**Say it aloud:** "I use a generation counter, so a slow waiter from the last round can't be confused with an early arrival for the next."
