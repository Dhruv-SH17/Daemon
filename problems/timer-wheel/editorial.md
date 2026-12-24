## Approach

Read times as base-64 numbers. Compare a timer's deadline with `now`, and find the **highest digit that differs**. The position of that digit is the level, and the deadline's digit there is the slot. XOR finds it in constant time:

```cpp
level = (std::bit_width(deadline ^ now) - 1) / 6;
slot  = (deadline >> (6 * level)) & 63;
```

Eleven levels cover all 64 bits, so there's no maximum delay and no overflow list.

## Two facts that follow

**Lower levels are always due first.** A timer on level L agrees with `now` in every digit above L. So it's due before `now`'s digit L + 1 next changes, and every timer on a higher level is due after that. The next event is therefore the first occupied slot on the lowest occupied level. With a 64-bit mask per level you find it with `std::countr_zero`, and jump straight there. That is how idle time is skipped.

**Equal deadlines stay in order.** Take two timers with the same deadline, A scheduled before B. If both are on the same level they're in the same slot, and A is ahead of B in its list. Could B be on a lower level while A is still on a higher one? No. B's level depends only on the deadline and `now`, and A cascades at the moment `now` enters its slot, before any callback runs. So for any given `now`, A and B have the same level. As long as you append to lists and cascade from head to tail, they stay in order.

The common alternative is to choose the level by the size of the delay: under 64 ticks goes on level 0, and so on. That breaks the order. At tick 90, a new timer with delay 10 goes straight into the level 0 slot for tick 100, while an older timer for tick 100 is still on level 1. You would then have to sort each slot, or accept an undefined order.

## advance

1. Find the next occupied slot, and the first tick it covers. If that is after `target`, set `now` to `target` and stop. Everything stays correctly placed, because no pending timer's differing digit has changed position.
2. Set `now` to that tick.
3. If the slot is on a higher level, cascade it: insert each of its timers again. Each one lands on a lower level.
4. If it's on level 0, fire its timers one at a time, from the head.

## Callbacks that change the wheel

- Remove the timer completely, and move its callback out of the node, *before* you call it. A callback that schedules may make the node storage reallocate, and if the callback were still in there it would be destroyed while running.
- Read the head of the list again after each callback. Don't hold an iterator, and don't move the whole slot aside first: a callback must be able to cancel a timer later in the same slot.
- A callback can't add to the slot that's being fired, because every new deadline is after `now`. That's why a delay of 0 counts as 1.

## Cancelling

Nodes live in a vector and link to each other by index, so unlinking takes O(1). An id combines the node's index with a **generation** that goes up each time the node is released. A stale id has the wrong generation, so it's rejected even though the node is in use again.

## Complexity

| Operation | Cost |
|---|---|
| `schedule` | O(1), amortised over growth of the storage |
| `cancel` | O(1) |
| Firing a timer | O(1), plus at most 10 cascades during its life |

A cascade can move many timers in one tick. That is the price of a hierarchical wheel, and it shows up as an occasional latency spike.

## Follow-up questions

- Why not a binary heap? Insert and delete-min are O(log n), and cancelling needs either an index into the heap or lazy deletion, which leaves dead entries behind. For a few dozen timers a heap or even a sorted array is simpler, and probably as fast.
- How can you avoid cascading? Accept less precision for longer delays, and fire timers directly from the higher levels. Linux changed to that design in kernel 4.8, since most long timers are timeouts that get cancelled anyway.
- How would you get rid of the allocation in `std::function`? Use a callable with a fixed inline buffer, or store a function pointer and a context pointer.
- How would you drive it in an event loop? Read the clock, call `advance`, then handle I/O. The slot search also tells you how long you can sleep before the next timer.
