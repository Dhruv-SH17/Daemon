This is the third mutex in Ulrich Drepper's paper "Futexes Are Tricky", and glibc's normal mutex uses the same three states.

**Why three states?** With only "free" and "locked", `unlock` can't tell if anyone is asleep, so it would need a system call every time.

**Why does the wait take a value?** Between seeing 2 and going to sleep, the holder may unlock and send its wake-up. The kernel compares the word with 2 while holding its own lock on the wait queue. If it has changed, the call returns at once, and the loop tries again.

**Why does a woken thread set 2?** Suppose A and B are asleep and one unlock wakes A. If A sets 1, its own unlock sees no waiters, and B sleeps for ever. Setting 2 may cost one unneeded wake-up, which is harmless.

`FUTEX_WAIT` can return early, because of a signal for example, so the loop is required.

A real library adds a short spin before sleeping, because a sleep and a wake-up cost microseconds, and many critical sections last less than 100 ns.

**Say it aloud:** "Without contention it's one compare-and-swap in user space. The kernel is only involved when a thread has to sleep."
