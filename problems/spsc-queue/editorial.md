## Approach

Let `head` and `tail` increase forever, and mask them only when indexing the buffer. Then `tail == head` means empty and `tail - head == Capacity` means full, so no slot is wasted. Unsigned wraparound is well defined, so the subtraction stays correct even if the counters overflow.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| Load your own index | relaxed | No other thread writes it |
| Store your own index | release | Publishes the slot you just finished writing or reading |
| Load the other index | acquire | Pairs with that release, so the slot's contents are visible |

If the producer's store were relaxed, the consumer could see the new `tail` before the data in the slot. x86 doesn't reorder a store with an earlier store, so there the bug only appears if the compiler reorders them. ARM hardware can reorder them itself.

## Performance

- **Separate cache lines.** If both indices shared a line, every push would invalidate the consumer's copy and every pop the producer's. This is false sharing.
- **Cached indices.** Each side keeps a private copy of the other's index and reloads it only when the queue looks full or empty. Most operations then avoid touching a line owned by the other core.

## Follow-up questions

- How would you support a `T` that isn't default-constructible? Use raw aligned storage with placement new.
- How would you add a batched pop? Read `tail` once, copy several items, then store `head` once.
- What changes with two producers? They race for the same slot, so you need an atomic read-modify-write to claim it, and per-slot sequence numbers to publish it.
