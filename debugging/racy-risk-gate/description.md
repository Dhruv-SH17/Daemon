## Prerequisites

- Data races, and what ThreadSanitizer can and can't see: [Threads and races](/learn/threads-and-races)
- Waiting and waking: [Mutexes and condition variables](/learn/mutexes-and-condition-variables)
- Races that remain when every access is locked: [Concurrency hazards](/learn/concurrency-hazards)

## Task

`RiskGate` is the last check before an order is sent. A strategy thread calls `try_reserve`, and sends the order only if the answer is `accepted`. Each account has a limit on the total of its open orders. When an order is filled or cancelled, `reduce` or `release` gives the room back. Many threads share one gate.

It has worked in every test, but production has seen this:

> - Twice this month, an account was over its limit, by exactly one order.
> - One account showed 500 in use with no open orders. It stayed like that until the restart.
> - After an emergency stop, `drain()` returned, and one more order went out.
> - Shutting down sometimes hangs, with two threads in `wait_until_flat`.
> - The daily count of accepted orders is a little lower than the exchange's.

Find the causes and fix them.

## Requirements

- An account's open orders never add up to more than its limit, unless the limit is lowered while they're open.
- An order id that's open can't be accepted again, whichever threads try.
- Once `halt()` has returned, no order is accepted until `resume()`. After `drain()` has returned, no account that it waited for has open orders.
- When an account's last order closes, every thread that's waiting for that account wakes up.
- `stats()` can be called at any time, and its counts are exact once the other threads have finished.
- Accounts must still be independent: don't put the whole gate under one mutex.
- Keep the public functions. The tests run with ThreadSanitizer.

## Example

```cpp
RiskGate gate;
gate.add_account("ACC1", 1000);
gate.try_reserve("ACC1", 1, 600);  // accepted
gate.try_reserve("ACC1", 2, 500);  // over_limit
gate.reduce("ACC1", 1, 200);       // order 1 has 400 left
gate.try_reserve("ACC1", 2, 500);  // accepted
gate.headroom("ACC1");             // 100
```

## Why this matters

"Is this class thread-safe?" is a favourite interview question, and "every member is protected by a mutex" isn't a full answer. A lock makes one step safe. A rule such as "never over the limit" usually takes several steps, and they need to be under the same lock.
