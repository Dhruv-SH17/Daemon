## Task

`PositionLimits` checks every fill against a limit for its symbol. It's right, but too slow. A colleague has left a note that says the `std::map` is to blame. You have a profile, so you don't need to guess.

Limits are set for 2,000 symbols, and the strategy trades 50 of them. The debug log is off.

**Samples**, as a share of the whole run:

| Function | Total | Self |
|---|---|---|
| `on_fill` | 99% | 6% |
| `within_limit` | 50% | under 1% |
| `limits` | 48% | under 1% |
| `describe` | 43% | 3% |
| `snprintf` and what it calls | 38% | 38% |
| Copying memory, called from `limits` | 44% | 44% |

**Counters**, for each fill:

| | |
|---|---|
| Instructions | 3,058 |
| Instructions per cycle | 3.8 |
| Cache misses | 0.02 |
| Branch misses | 4 |

Find what's really slow, and make `on_fill` at least 4 times as fast with the log off.

## Requirements

- `on_fill`, `position` and `limits` give the same answers as before.
- With the log on, it gets exactly the same lines as before. It can be switched on or off at any time.
- Keep the names of the classes and their public functions. You may change what they return, as long as `p.limits()` can still be compared with a vector.
- Change as little as you can. You don't need a new data structure.

Before you edit anything, say what you expect each change to gain. Then check it against the speed that the judge reports.
