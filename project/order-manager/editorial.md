## Approach

Keep one small state machine for each side of each instrument, and always describe the situation as "what's live" and "what's wanted". Every event then does the same two things: update what's live, and call one function that moves it towards what's wanted.

| Live order | Target | Action |
|---|---|---|
| None | Nothing | Nothing |
| None | Something | Check the limits, then send |
| Suits the target | Any | Keep it |
| Doesn't suit the target | Any | Cancel, once |
| Cancel sent | Any | Wait |

Because only the newest target is stored, ten changes during one round trip lead to one replacement, not ten.

## Why wait for the cancel?

Sending the cancel and the replacement together is faster. But if the old order has already filled, both can fill, and you hold twice the quantity you allowed for. The checks must then count the old order and the new one together. Many real systems do that, or use the exchange's cancel/replace message, which swaps the order in one step. Waiting is the simple version that can't go wrong.

A fill clears the target because the target was computed from the old position. Sending it again would repeat a decision that no longer has a basis.

## Finding the order

The reference builds each id from a counter and the slot's index: `counter * slots + index`. Then `id % slots` finds the slot, with no hash table. The slot also stores the full id, so a late reply about an older order doesn't match.

## The rate limit

A counter that resets at the start of each second allows twice the limit: a full burst just before the reset, and another just after. The reference keeps the times of the last `max_per_second` orders in a ring. The oldest entry is the only one that matters: if it's at least a second old, there's room for one more. That's constant time, and exact.

## Overflow

`price * qty` can overflow for a corrupt price, and an overflowed check may pass. `-price` overflows too, for the lowest 64-bit value. Dividing the limit by the quantity, then comparing the price with both signs of the result, avoids both.

## Complexity

Every operation is O(1), apart from `halt`, which visits each slot. Nothing is allocated after construction.

## Follow-up questions

- **The connection drops with orders live. What now?** You don't know which of them filled. Ask the exchange for the state of your orders, or use its cancel-on-disconnect feature, and don't quote until the two views agree.
- **Why halt on an unknown fill instead of logging it?** Your position is now unknown, so every later check could be wrong. Stopping is cheap compared with trading on a wrong position.
- **Is the position check enough?** It assumes the whole order fills, for one instrument. Firms also limit the total across instruments, losses, and orders in flight on other machines.
- **How do you reduce the position after a halt?** Usually by hand or with a separate tool. The code that just proved it was wrong shouldn't be the one to fix it.
