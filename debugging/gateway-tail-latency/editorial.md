## Finding it

**Start with the disagreement.** Two measurements differ, so at least one is wrong, and you can't trust the load test to confirm a fix. Read it first.

It has two faults, and both make the result look better:

- It throws away anything over a millisecond.
- It times each order from when it was sent, not from when it was due. After a stall, the late orders look fast.

With a stall of 20 ms in 100 ms of orders, the old test reports a p99 of about 500 ns. The right answer is about 19 ms.

**Then find what can wait.** Go through `send` and mark everything that isn't plain arithmetic on memory that's already there:

| Step | Can wait for | How often |
|---|---|---|
| Look up the symbol | The heap | Only for symbols over 15 characters |
| Throttle | The heap | Every 64 messages |
| Build the message | The heap | Every order |
| Build the log line | The heap | Every order |
| Write the log | The file | Every 64 lines |

**Count, don't time.** Replace `operator new` with one that counts, or put a breakpoint on it after the warm-up. "Zero allocations in 3,000 orders" is a test that gives the same answer on every computer. For the file, `strace -c` or `strace -T -e trace=write` shows the calls and how long each took.

## The fix

- The log stores plain values in a vector whose memory is reserved. `flush` turns them into text.
- One string is reused for the messages. `clear` and assignment keep its memory.
- The throttle uses a ring, and the map can look up a `std::string_view`.
- The load test measures from the time each order was due, and keeps every sample.

**Watch the symbol in the log.** Storing the caller's `std::string_view` avoids a copy, but the text is now read later, when that memory may hold something else. A fixed array of 32 characters is the simple answer.

**Why isn't a bigger batch enough?** It makes slow orders rarer and each of them slower. The p99 improves and the maximum gets worse.

## How to prevent it

- Test for allocations on the critical path in every build.
- Record time stamps outside the program, at the network card or a switch, and compare them with your own.
- Never drop outliers without reporting how many there were.

## Follow-up questions

- **What if there's never a quiet moment?** Hand the lines to another thread through a queue with one producer and one consumer. The hot path then only copies a struct.
- **What should happen if the log's buffer is full?** Either wait, drop lines and count them, or stop trading. This code waits. It's a decision to make on purpose, because the log may be a legal record.
- **What else causes a slow tail without any allocation?** Page faults on memory that's touched for the first time, other programs on the core, and caches and branch predictors that have gone cold in a quiet period.
- **Does reserving memory prevent page faults?** Not by itself. Touch the pages at the start, and lock them with `mlockall`.
- **Why report p99.9 and the maximum as well as the median?** A strategy sends many orders. With 100 in a burst, the chance that at least one is in the slowest 1% is about 63%.

Say it aloud: "First I'd check that the test measures from when each order was due. Then I'd count the allocations and system calls in `send`, because the average hides them."
