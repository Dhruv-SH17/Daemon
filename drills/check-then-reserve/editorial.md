This is a **race condition without a data race**. Each call is safe alone, but the answer from `available` may be out of date by the time `add` runs. The fix is to make the check and the update one critical section.

`reserve` can't simply lock and then call `available`, because `std::mutex` isn't recursive and the thread would wait for itself. The usual pattern is a private helper that expects the lock to be held, with a name or a comment that says so.

The same flaw appears in `if (!queue.empty()) queue.pop()` and `if (!file_exists(f)) create(f)`. An interface that combines both steps, such as `try_pop`, removes it.

**Say it aloud:** "Locking each function makes each function atomic, not the sequence. The lock has to cover the decision and the action that depends on it."
