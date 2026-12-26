The last part worked because the moment when a candle goes out never changed. Now it does, for every candle, each time a door opens. So ask the same question again: what *doesn't* change?

Take two candles, with 10 and 25 seconds left. The doors open and close as they like, and the first goes out. What has the second lost? Exactly 10 seconds' worth. **All candles burn at the same rate, so they all lose the same amount.** How long that took doesn't matter.

So let the clock count wax burned, not seconds:

- `advance(seconds)` adds `seconds * rate` to the clock.
- `draught(rate)` changes one number.
- `light` stores what the clock will say once this candle's own wax has burned.

The heap, the numbering and the loop stay as they were. The order in the heap is right whatever the draught does, because the candle with the least wax left always goes out first.

**Why the obvious fixes fail**

- **Working out new times at each draught** is O(n) each time. It also has to round. A candle with 10 seconds in it, at a rate of 3, ends after 3 and a third seconds. Store 4, and you've given the candle two thirds of a second that it doesn't have. After 3 seconds it seems to have a whole second left, which is 3 units of wax at this rate, when really it has 1. A `double` hides the error for a while instead of removing it.
- **Keeping a list of past draughts**, and adding them up for each candle, gets slower as the list grows.

**Where the rounding belongs.** Everything inside is a whole number of units of wax, so it's exact. Seconds appear only in `next_out`, on the way out, and it rounds up: after 3 seconds the candle is still burning. With a rate of 0, the division would crash, and the honest answer is "never".

| Operation | Cost |
|---|---|
| `light` | O(log n) |
| `draught`, `next_out` | O(1) |
| `advance` | O(1), or O(k log n) when k go out |

**If your last answer stored times in some other sorted container**, nothing in it needs to change either. Only the meaning of the number does.

**Say it aloud:** "I don't care when a candle goes out, only how much has to burn first. That's the same for all of them, so I'll run the clock at the speed of the draught."

**Follow-up: some candles stand in glass jars, and the draught doesn't reach them.** Keep two clocks and two heaps, one that counts seconds and one that counts wax. `advance` merges what comes out of both. To put them in order you compare two fractions of a second, which you can do exactly by multiplying instead of dividing.

**Follow-up: where else does this idea appear?** Wherever many things share one changing rate. A server that divides its time equally between its jobs can keep one count of the work that each has received, and order the jobs by the count at which they finish.
