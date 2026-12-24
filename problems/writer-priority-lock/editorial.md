## Approach

Write the two entry conditions before anything else:

| Who | May enter when |
|---|---|
| Writer | no writer inside, and no readers inside |
| Reader | no writer inside, and **no writer waiting** |

Every function then changes the state under the internal mutex, and wakes whoever might now be able to enter. The second half of the reader's condition is the whole of writer priority. Take it away and you have the simple lock from the drill.

Two condition variables let you wake the right group. When the lock becomes free, wake one writer if any is waiting, and otherwise all the readers.

## The traps

- **A timed-out writer.** Readers may be asleep only because this writer was waiting. When it gives up, nobody is going to unlock anything on their behalf, so it must wake them itself. Without that, readers sleep on beside a lock that they could share.
- **Downgrade as `unlock` plus `lock_shared`.** A waiting writer gets in between, and changes the data that you meant to go on reading. With writer priority it always will.
- **`notify_one` for readers.** Several can enter, so wake them all.
- **The writer count and a timeout.** The count must go down on both paths. If it leaks, readers are locked out for ever.

`wait_for` with a predicate checks it one last time at the deadline. So a writer that's notified just as it times out still gets the lock, and the wake-up isn't wasted.

## Complexity

Every operation is constant time, apart from waking the readers. An uncontended `lock_shared` costs one lock and unlock of the internal mutex.

## Follow-up questions

- **Can readers starve now?** Yes, if writers keep coming. A fair lock serves everyone in order of arrival, or lets in the waiting readers as a batch after each writer.
- **Why mustn't a reader lock twice?** If a writer starts waiting between the two calls, the second waits for the writer, which waits for the first. That's a deadlock.
- **Why is there no upgrade from reader to writer?** Two readers that both upgrade would each wait for the other to leave. Some libraries offer an "upgradeable" mode that only one reader can hold at a time.
- **When is this slower than a plain mutex?** When critical sections are short. Each reader still writes to shared state twice on the way in and out, so its cache line bounces between cores. Measure before you choose it.
- **What would you use for data that's read on the critical path?** A [seqlock](/problems/seqlock) for a small value, or read-copy-update for a large one. Readers then write nothing shared.
