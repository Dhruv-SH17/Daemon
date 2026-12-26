The first design keeps the seconds left. Ask how many of those numbers change when a second passes: all of them. That's where the work comes from, so look for something about a candle that doesn't change.

**The moment it goes out doesn't.** A candle lit at noon that burns for an hour goes out at one o'clock, however often you look. So keep one clock, and store on each candle what the clock will say at the end. Now time passes by changing one number.

**Then which candles do you check?** If the one that goes out first is still burning, so are all the others. A heap with the earliest on top finds it at once.

| Operation | Before | Now |
|---|---|---|
| `light` | O(n) | O(log n) |
| `advance`, nothing goes out | O(n) for each second | O(1) |
| `advance`, k go out | O(n) for each second | O(k log n) |

**Fixes that don't go far enough**

- **Subtract `seconds` from every candle in one go.** That handles a trillion seconds, but each visit still touches every candle. You also have to sort those that went out, because the numbers go below zero by different amounts.
- **Jump from one candle going out to the next, subtracting each time.** The time passed is no longer a problem, but it's worse if many go out in one visit: O(n) for each.

**The trap** is the order. A heap makes no promise about equal items, and comparing ids after the time gives the order of the ids. Number the candles as they're lit, and compare that second.

A `std::set` or `std::multimap` ordered by the moment works too. It uses more memory, but it can remove a candle from the middle.

**Say it aloud:** "What's left changes every second for every candle. When it ends never changes. So I'll store the end, and moving time forward costs nothing."

**Follow-up: someone wants to snuff out one candle early.** Use a `std::set` and a hash map from id to the entry. Or keep the heap, mark the candle as gone, and skip it when it reaches the top.

**Follow-up: the clock could overflow.** Here it can't, because the total is limited. At one step per nanosecond, 63 bits last about 292 years.
