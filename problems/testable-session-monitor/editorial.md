## Approach

Find what makes the old code hard to test: it **asks** for the time, it **sleeps**, and it **writes** to a socket. Each becomes something that's passed in, or that the caller does:

| Old | New |
|---|---|
| `steady_clock::now()` | `Clock`, which a test sets by hand |
| `sleep_for` in a thread | `next_deadline`, and the caller's own event loop |
| A socket | `Link`, which a test records |

What's left is a small state machine with three times in it: last sent, last received, and when the unanswered test request went out.

Rules 1 and 2 are the same rule. Both act on silence of length `patience`. The only difference is where the silence is measured from: the test request if there is one, or else the last message. So one function, `silence_due`, serves both. `poll` and `next_deadline` then use the same two due times, and can't disagree.

## The traps

- **A late poll.** If the process stalls for an hour, measuring everything from the last message would disconnect as soon as it wakes, although the peer may have been fine. Timing rule 1 from the test request fixes this.
- **Reading the clock twice.** Two calls to `now` can give two different times, so a poll could decide that a test request is due with one and record another. Read it once and pass it on.
- **What counts as sent.** A test request shows that you're alive, so it puts off the next heartbeat.

## Testing it

The example in the description is a complete test, and it runs in microseconds. The last test in the suite is stronger. It checks a **property**: polling every millisecond and polling only at `next_deadline` must do exactly the same things. That needs no expected values, and covers thousands of schedules.

## Trade-offs

- **Interfaces or a template?** Virtual calls are simple, and this code runs a few times a second. On a hot path, `template <class Clock>` costs nothing at run time, but the code moves into headers.
- **Return actions instead of calling a link?** `poll` could return `Action::heartbeat` and send nothing. Tests then need no fake at all. The interface suits code that has several things to call.
- **Pass the time as an argument?** `poll(now)` needs no `Clock` either, and suits event loops that already read the clock once for each turn. It relies on every caller passing a sensible value.

## Follow-up questions

- **How does the caller use `next_deadline`?** As the timeout for `epoll_wait`, or for a timer. With no deadline, it waits forever.
- **What still needs a real integration test?** The thin parts you injected: that the real link sends valid bytes, and that the loop calls `poll` on time. One or two slow tests are enough.
- **Why `steady_clock` in production?** The system clock can be adjusted, even backwards. That could cause a disconnect or hide a dead peer.
