One mutex guards `data_`, and **every** access takes it, including the read. The usual mistake is to lock only in `record`. A read that overlaps a write is a data race too, and here it could return a new `count` with an old `total`.

Three separate atomics would remove the undefined behaviour, but not the bug. A reader could still see fields from different moments, so an average worked out from them would be wrong.

The mutex is `mutable` because locking doesn't change the object as far as callers can see.

On a critical path, you'd go further and give each thread its own stats, then merge them when someone asks.

**Say it aloud:** "A mutex protects an invariant, not a variable. The invariant here is that the three fields describe the same calls, so both the writer and the reader must hold the lock."
