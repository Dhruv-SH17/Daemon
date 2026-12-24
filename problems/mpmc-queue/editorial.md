## Approach

This is Dmitry Vyukov's bounded MPMC queue. `tail_` and `head_` count positions, and only ever increase. Position `p` uses slot `p % Capacity`, and that slot's sequence number says what may happen next:

| `seq` | Meaning |
|---|---|
| `p` | Empty. The producer that claims `p` may write |
| `p + 1` | Full. The consumer that claims `p` may read |
| `p + Capacity` | Empty again, for the producer one lap later |

A push has three steps:

1. **Claim.** If the slot's `seq` equals the position, try to move `tail_` on with a compare-and-swap (CAS). Only one producer can win.
2. **Write** the value. The slot now belongs to this thread alone.
3. **Publish** by storing `p + 1` in the slot's `seq`.

A pop mirrors this, and ends by storing `p + Capacity`.

If `seq` is behind the position, the slot hasn't been freed since the previous lap, so the queue is full. If it's ahead, another producer took the position first, so reload and retry. Subtracting as unsigned and converting to signed keeps this right even if the counters wrap.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| Load of `seq` | acquire | The producer must see that the last consumer has finished reading. The consumer must see the value |
| Store of `seq` | release | Publishes the write, or hands back the slot after the read |
| Loads and CAS on `tail_` and `head_` | relaxed | They only decide who owns a position. No data is passed through them |

There are two release and acquire pairs, and people often miss the second. If the consumer's store were relaxed, the next producer could overwrite the slot while the consumer was still copying from it. ThreadSanitizer reports all four possible weakenings, and we checked each one repeatedly.

## Is it really lock-free?

Not in the strict sense. Lock-free means that some thread always makes progress, whatever happens to the others. Here, if a producer is descheduled between claiming a slot and publishing it, consumers can't get past that slot, even if later ones are full. Once a lap is complete, producers are stuck too.

It uses no locks, and the vulnerable window is a few instructions long, so it works well in practice. But say this before the interviewer does.

## Performance

- Producers contend on `tail_` and consumers on `head_`. Separate cache lines stop the two groups from disturbing each other.
- Neighbouring slots may share a cache line. Aligning each slot to 64 bytes avoids that false sharing, at the cost of memory.
- On our Zen 5 laptop, with two producers and two consumers, a message took roughly 20 to 45 ns, against 70 to 80 ns with a mutex. All threads still fight over the same two counters, so adding threads doesn't raise the total throughput much.

## Complexity

Each operation is O(1) without contention. A CAS can fail many times under contention, so no single thread is guaranteed to finish in a fixed number of steps.

## Follow-up questions

- **Why not `fetch_add` instead of a CAS loop?** `fetch_add` always succeeds, so a producer would own a position before knowing whether there was room. It can't back out, so it has to wait. That suits a blocking queue, and it scales better under contention.
- **Why must `Capacity` be at least 2?** With one slot, "full at `p`" and "empty for `p + 1`" are both `seq == p + 1`, so they can't be told apart.
- **Why isn't a full/empty flag in each slot enough?** A slow thread could mistake the slot's state on a later lap for the one it was waiting for. The sequence number identifies the lap.
- **How do you get lower latency?** Avoid the sharing. Give each producer its own SPSC queue, and let the consumer poll them all.
- **What if copying `T` throws?** The position is already claimed, so the slot would never be published and the queue would jam. Require types that don't throw, or construct the item before claiming.
