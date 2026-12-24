## Finding it

**Start with the tool.** ThreadSanitizer reports a data race on `stats_`, with two stacks: both threads hold a mutex, but not the same one. That explains the counts that are too low.

It's tempting to stop when the tool goes quiet. The rest of the report isn't explained yet, and ThreadSanitizer only knows about accesses that aren't synchronised. It doesn't know your rules.

**Then look at the gaps between locks.** For each public function, list what it checks, what it does, and where it unlocks in between:

| Function | Checks | Then | Same lock? |
|---|---|---|---|
| `try_reserve` | Room, and that the id is new | Takes the room | No |
| `try_reserve` | Not halted | Takes the room | No |
| `resize`, `reduce`, `release` | The order is open | Changes it | Yes |
| `headroom` | Reads the limit | Reads what's used | No |

The first two rows explain the account over its limit, the 500 that never comes back, and the order that followed the emergency stop.

**Then look at the waiting.** For a program that hangs, attach a debugger and run `thread apply all bt`. Here it shows threads in `condition_variable::wait` while the account has no open orders. The condition is true, so a wake-up is missing.

## The fix

- `check` becomes `reserve`. It looks at the halt flag, the id and the room, and takes the room, all under the account's lock. The journal is still written outside it.
- The counters get their own mutex. It's always taken after an account's, never before, so the two can't deadlock.
- `notify_one` becomes `notify_all`.
- `headroom` reads both numbers under one lock.

**Why is checking the flag under the lock enough?** `drain` sets the flag and then locks the account. A reservation either had the lock before that, so `drain` sees its order and waits, or gets the lock afterwards, and sees the flag. The early check can stay, as a quick way out.

## How to prevent it

- Write next to each mutex which data and which rule it protects. "`used` is never more than `limit`" would have shown that `check` alone isn't enough.
- Be suspicious of a function that locks, returns a `bool` or a decision, and unlocks. Its answer may already be out of date.
- Test rules with threads that start together at a barrier, many times over.

## Follow-up questions

- **Could `used` be an atomic, without a mutex?** For the limit alone, yes: loop with `compare_exchange_weak`, and only add if there's room. A plain `fetch_add` after a check has the same gap. The set of open ids still needs its own protection.
- **The counter mutex is shared by all accounts. Is that a problem?** It's held for a few instructions, but every order takes it. If it shows up in a profile, keep counts for each account and add them up in `stats()`.
- **When is `notify_one` right?** When every waiter waits for the same thing, and each event is used up by one of them, as with one item in a queue.
- **Would `std::recursive_mutex` help?** No. The problem is a lock that's released too early, not one that's taken twice.

Say it aloud: "Each access is locked, but the check and the update aren't one step. I'd move both into one critical section, and re-check the halt flag there too."
