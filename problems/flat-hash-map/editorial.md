## Approach

Keep one array of slots, each with an id, a value and a `used` flag. The flag is separate because every id is valid, so no id can stand for "empty".

One helper does most of the work. `locate(id)` starts at the home slot and walks forward until it finds either the id or an empty slot. Since the table is at most half full, there is always an empty slot, so the loop ends.

- `find`: call `locate`, and check whether the slot is used.
- `insert`: call `locate`. If the slot is empty, grow if needed (then locate again) and write the entry.
- `erase`: call `locate`, then close the gap.

## Backward-shift deletion

A lookup stops at the first empty slot. So if you just empty a slot in the middle of a run, the entries after it that had probed past it can no longer be found.

To fix this, walk forward from the hole at each used slot `j`. The entry there may move into the hole only if the hole lies between its home slot and `j`. Otherwise it would end up before its home slot, where no lookup would find it. After a move, the hole is at `j`. Stop at the first empty slot.

The wraparound makes the comparison tricky. Measure both distances backwards from `j`, modulo the capacity:

```cpp
((j - home) & mask) >= ((j - hole) & mask)   // the entry may move
```

`home <= hole` gives the right answer until a run crosses the end of the array.

## Complexity

With a good hash and at most 50% load, a successful lookup looks at 1.5 slots on average and an unsuccessful one at 2.5 (Knuth's classic result for linear probing). A bad hash can still make everything O(n).

## Trade-offs

- **Load limit.** A higher limit saves memory but makes runs grow quickly. At 75% load the averages are 2.5 and 8.5 slots.
- **Hash.** Linear probing is sensitive to clustering. If ids share their low bits (a venue code, say) and you use the id itself as the hash, they all have the same home slot. `std::hash` for integers is the identity in libstdc++. That works there because its bucket counts are primes.
- **Large values.** If `V` is large, each slot spans more cache lines and shifting costs more. Store the values in a separate pool, and keep an index in the slot.
- **Growth.** Doubling moves every entry at once, which is a latency spike. In production, reserve enough at the start of the day.

## Follow-up questions

- When are tombstones acceptable? When deletes are rare, or when you can rebuild at a quiet time. They also keep other entries in place, so pointers to them survive an erase.
- What does Robin Hood hashing add? An insert may displace an entry that is closer to its home slot. That evens out the probe lengths, so the worst case improves.
- What do Swiss tables do differently? They keep one byte of metadata per slot, and compare 16 of them at a time with SIMD. That allows a much higher load.
- If ids are dense and increasing, do you need a hash map at all? No. An array indexed by `id - first_id` is faster still.
