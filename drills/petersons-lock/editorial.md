Suppose both threads want the lock. Both write `turn_`, and the last write wins. The thread that wrote last gave the turn away, so it waits, and the other goes in.

That argument assumes that each thread's flag is **visible** before it checks the other's. This is store-then-load to different addresses, the one pattern that release and acquire don't order, and the one that x86-64 reorders. With `release` and `acquire`, each thread's store can sit in its store buffer while it reads the other's flag as `false`, and both go in. The tests see that happen on real hardware.

`seq_cst` puts all of these operations into one order that every thread agrees on. `unlock` only has to publish what was done inside, so `release` is enough.

Nobody uses this lock in practice. An atomic exchange is simpler, works for any number of threads, and costs about the same, because the `seq_cst` store is an `xchg` on x86-64 anyway. It's an interview favourite because it shows whether you know what `seq_cst` is for.

**Say it aloud:** "Each thread writes its own flag and reads the other's. Only sequential consistency guarantees that they can't both read the old value."
