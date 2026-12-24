## Approach

The work is split in two.

**The logging thread** claims a slot, copies the raw values, and publishes the slot. Each argument becomes 64 raw bits and a one-byte type, chosen at compile time by `encode`. A whole record, with its sequence number, fits in one 64-byte cache line.

**The background thread** takes records in order, formats each one, calls the sink, then frees the slot.

The shared ring uses a sequence number in each slot, as in a bounded MPMC queue. Because there's only one consumer, its position is a plain local variable.

## The drop policy

There are three options when the ring is full:

| Policy | Cost |
|---|---|
| Wait for space | A slow disk now stalls trading |
| Overwrite the oldest | The producer interferes with a record that may be being read, and you lose the start of the incident |
| **Drop the newest and count it** | You lose recent records, but the hot path stays bounded and you know how many went missing |

Dropping is only acceptable if it's visible, which is why there's a counter. A real logger also writes a line such as "412 records dropped" when space returns. If a record must never be lost, as with an audit trail, it shouldn't go through a logger that can drop.

## What flush waits for

`flush` reads `tail_` once and waits until `written_` reaches that value. Two shortcuts are wrong:

- Waiting for an empty ring may never finish if other threads keep logging.
- Watching slots become free, or records be taken, isn't enough unless that happens after the sink returns.

`written_` is stored with release and read with acquire. That makes the sink's side effects visible to the thread that called `flush`.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| Publish a slot (`seq = p + 1`) | release, read with acquire | The background thread sees the whole record |
| Free a slot (`seq = p + capacity`) | release, read with acquire | The next producer can't overwrite a record that's still being read |
| CAS on `tail_`, and `dropped_` | relaxed | They're only counters |
| `stop_` | release and acquire | Records logged before the destructor are visible to the final check |

The background thread reads `stop_` **before** checking the ring. In the other order, it could find the ring empty, then see the flag, and miss a record logged in between.

## Why the background thread polls

It would be neater for `log` to wake it, but notifying a sleeping thread is a system call, which can cost more than the rest of `log` put together. So it checks the ring, and sleeps for 50 microseconds when there's nothing to do. If you can spare a core, spin instead.

## Complexity

`log` is O(1), plus retries when threads compete for `tail_`. On our Zen 5 laptop, with one thread and the background thread idle, a call took about 7 to 8 ns. Formatting the same line with `snprintf` took 130 ns or more.

## Follow-up questions

- **Shared ring or one per thread?** A ring per thread has a single producer, so it needs no compare-and-swap, and busy threads don't slow each other down. The cost is registering threads, more memory, and merging by timestamp if you want one ordered file.
- **How would you log strings?** For string literals, store the pointer. Otherwise copy the bytes into the record, with a fixed limit. Storing a pointer to a temporary string is the classic bug here: it's gone by the time the background thread reads it.
- **How do you avoid passing format ids by hand?** Register each call site once. A macro with a static variable can do it, or it can happen at compile time. You can also skip text altogether: write binary records and decode them offline.
- **What happens if the process crashes?** Records in the ring are lost, and those are the ones you most want. Put the ring in a memory-mapped file or shared memory, so that another process can read it afterwards.
- **What timestamp would you use?** `rdtsc` takes a few nanoseconds. Convert it to wall-clock time on the background thread, using a calibration that's refreshed regularly.
- **What if one thread stalls between claiming a slot and publishing it?** The background thread waits at that slot, so later records and any `flush` are delayed. A ring per thread limits this to the stalled thread's own records.
