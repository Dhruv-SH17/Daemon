## Approach

Three rules do nearly all the work:

1. **Log first, memory second.** Append the change, sync, and only then apply it. If the write fails, nothing has to be undone.
2. **One batch, one record.** The checksum turns a multi-key change into a single yes-or-no question: is this record intact? That's what makes the batch atomic.
3. **Never write after garbage.** Recovery stops at the first bad record, so anything added behind one is lost. Cut the log before using it.

A snapshot is one large batch of puts in the same frame, so the same code reads both files.

## Why the steps are in that order

| Crash point | What's on disk | After recovery |
|---|---|---|
| During the append | Part of a record | The old state, and the partial record is cut off |
| After the append, before the sync | All, part or none of it | Either state. The caller was never told that it succeeded |
| After the sync | The whole record | The new state |
| Checkpoint: after the snapshot, before the cut | New snapshot, old log | The log is replayed over the snapshot, with the same result |

The last row works because each record says "set this key to that value". Applying such a record twice is the same as applying it once. If a record said "add 5", replaying it would count twice. You'd then need a sequence number in the snapshot, and would skip records up to it.

## After a failed sync

It's tempting to retry. On Linux, a failed `fsync` may mark the unwritten pages as clean, so the next call can succeed although the data never reached the disk. The safe response is to stop, reopen and see what the log holds. That's why the store refuses further writes.

## Complexity

A commit costs O(size of the batch), plus one sync. A sync takes tens of microseconds on a fast data-centre SSD with power-loss protection, and often milliseconds on consumer drives. It dominates everything else here. A checkpoint is O(total data), and recovery is O(snapshot + log).

## Follow-up questions

- **How would you handle 100,000 small commits a second?** Group commit: collect the commits that arrive while one sync is running, write them together, and share the next sync. Each caller still waits until its own data is safe.
- **How would you checkpoint without stopping writes?** Start a new log file, write the snapshot from a frozen copy of the state, then delete the old log. Record which log the snapshot goes with.
- **How do you replace a file atomically?** Write a temporary file, `fsync` it, `rename` it over the old one, then `fsync` the directory.
- **What if the data doesn't fit in memory?** Write the sorted map out as an immutable run and keep several of them. That's an LSM tree.
- **What does this not protect against?** Losing the machine. For that, a second machine must have the record before you confirm it.
