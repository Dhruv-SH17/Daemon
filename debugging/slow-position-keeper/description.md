## Prerequisites

- What each operation on the standard containers costs: [STL internals](/learn/stl-internals) and [Complexity and hashing](/learn/complexity-and-hashing)
- How a profiler points you at slow code: [Profilers and counters](/learn/profilers-and-counters)

## Task

`PositionKeeper` reads the desk's fills, one line each. It keeps positions and profit for the risk screen, writes an audit log, and sends an alert when the total exposure goes over a limit.

A colleague wrote it last year, when the desk made a few hundred fills a day. Now it makes more than 100,000, in thousands of positions. This was reported:

> The risk screen is up to date in the morning, but falls further behind all day. By 3 pm it's minutes late, with one core at 100%. Restarting it helps, until it has read the day's fills again, which takes longer each time.

Nobody has reported a wrong number. Find out why it slows down, and fix it.

## Requirements

- The time to process a fill must hardly depend on how many fills or positions there already are. The tests compare the time for each fill early and late in the day, first with a few symbols, and then with thousands.
- Everything else must work as it does now: results, positions, profit, exposure, alerts, `recent()`, the audit log, the report and `roll_day`.
- Keep the public functions and their parameters. You may change `positions()` to return a reference. Private members are yours to change.

These are the rules the tests check, which the code already follows:

- A fill with an id that's been seen today is a duplicate, and changes nothing but its counter. After `roll_day`, ids can be used again.
- `gross_exposure()` is the sum of every position's quantity times its last price, ignoring signs. It includes positions from `load_position`.
- An alert is sent when a fill, a loaded position or a new limit takes the exposure from within the limit to above it.
- `recent()` returns the latest 256 fills, oldest first.

## Example

```cpp
PositionKeeper k(10'000'000);
k.process("E1|ACC1|MSFT|B|100|41000|1");  // applied
k.process("E2|ACC1|MSFT|S|40|41500|2");   // applied: realises 40 * 500
k.process("E2|ACC1|MSFT|S|40|41500|2");   // duplicate
k.gross_exposure();                       // 60 * 41500
```

## Why this matters

Code that's quadratic by accident is one of the most common performance bugs. It passes review because every line looks reasonable, and it passes testing because test data is small. "This service gets slower through the day: how would you find out why?" is a common interview question, and it's a common Tuesday too.
