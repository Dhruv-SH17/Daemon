Write the state and the two entry conditions first, and the code follows:

- a writer may enter when `!writer_ && readers_ == 0`
- a reader may enter when `!writer_`

The internal mutex guards those fields only for an instant. If a reader held it for its whole critical section, readers would exclude each other and the lock would be pointless.

**This lock can starve writers.** If readers overlap for ever, `readers_` never reaches zero. That's what the full problem, [Writer-Priority Lock](/problems/writer-priority-lock), fixes.

Interviewers like to ask when a reader-writer lock is worth having. Each reader still writes to the shared count, so its cache line moves between cores. For short critical sections, a plain mutex is often just as fast. It pays off when readers hold the lock for a long time and writes are rare.

**Say it aloud:** "Readers share the data, but they still fight over the reader count, so for very short reads this doesn't scale."
