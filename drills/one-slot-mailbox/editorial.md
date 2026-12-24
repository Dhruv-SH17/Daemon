The shape is always the same: lock, wait for a predicate, change the state, unlock, notify whoever was waiting for that change.

- **Wait with a predicate.** `cv.wait(lock, pred)` loops. Without the loop, a consumer can wake to find that another consumer has already taken the item, or wake for no reason at all.
- **Two condition variables.** With one, a `notify_one` meant for a consumer could wake a producer. The producer goes back to sleep, nobody else is woken, and every thread waits for ever. One condition variable with `notify_all` also works, but wakes threads that have nothing to do.
- **`notify_one` is enough here**, because one change to the slot lets exactly one thread continue.

A bounded queue is this same code with a `std::deque` and a capacity. You build that in [Blocking Queue](/problems/blocking-queue).

**Say it aloud:** "I wait in a loop because being notified is only a hint. The predicate, checked under the lock, is the truth."
