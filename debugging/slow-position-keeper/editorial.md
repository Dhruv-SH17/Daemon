## Finding it

The report has the main clue: the time for each fill grows through the day, and a restart helps. So look for work that depends on how much has been stored, not for slow arithmetic.

Two ways to see it:

- **Measure how it scales.** Time 1,000 fills, then 24,000. If each fill takes 10 or 20 times as long, something loops over the past.
- **Profile it late in the day.** `perf record` followed by `perf report` shows most of the time in `memmove`, `malloc` and string comparison. `perf report -g` shows who calls them: `write_audit`, `gross_exposure` and `already_seen`.

Then read `process` one line at a time, and write down the cost of each:

| Line | Cost for each fill |
|---|---|
| `already_seen` | Every id so far |
| `positions_[...]` | Logarithm of the positions: fine |
| `remember` | Up to 256 fills moved |
| `write_audit` | Every byte of the log so far |
| `check_exposure` | Every position, copied and then visited |

## The fix

- Append to the log with `+=`.
- Keep the ids in an `std::unordered_set`.
- Keep `gross_` as a running total. The rule is simple: whoever changes a position takes its old exposure off, and adds the new one.
- Return the map by reference, and use a `std::deque` for the recent fills.

Each cost hides the others. If you only fix the log, the profile moves to the next one, and the keeper is still quadratic. So measure after every change, and stop when the time for each fill is flat.

A running total has a price: it can drift from the truth if someone adds a new way to change a position. A test that compares it with the full sum after random fills catches that, and so does a debug assertion.

## How to prevent it

Add a test that checks scaling, not speed. Comparing two sizes on the same computer works on any hardware, and needs no agreed number of nanoseconds.

## Follow-up questions

- **The day has a million fills, and the set of ids uses too much memory. What now?** If the ids come from a counter, store ranges. If duplicates only come from a reconnection, keep the ids since the last known good point.
- **`unordered_set` sometimes takes a long time for one insertion. Why?** It grows and moves every element to new buckets. Call `reserve` at the start of the day.
- **Who should write the audit log?** Not this thread, if it goes to a disk. Pass the records to another thread through a queue.
- **Would you keep the exposure as a floating-point number?** A running total in floating point gathers rounding errors. Integers in cents don't.

Say it aloud: "It gets slower with uptime, so I'm looking for work that's proportional to history. I'll time each message at two sizes, then profile at the larger one."
