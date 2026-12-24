The only state is a count. `acquire` waits until it's positive and takes one, and `release` adds and notifies.

The trap is `release(n)` with a single `notify_one`. Two permits arrive, one sleeper wakes, and the other sleeps on next to a permit that it could have had.

`wait_for` with a predicate works out a deadline once, so spurious wake-ups don't extend it. It also checks the predicate one last time at the deadline, and returns that result.

How a semaphore differs from a mutex:

- A mutex has an **owner**: the thread that locked it must unlock it. Any thread can release a semaphore, so it can signal between threads as well as limit access.
- A mutex admits one thread. A semaphore admits up to N, such as ten connections to a gateway.

C++20 has `std::counting_semaphore` and `std::binary_semaphore`. Mainstream implementations take an uncontended permit with an atomic operation and no system call.

**Say it aloud:** "A semaphore is a counter you can wait on. It has no owner, which is why it works for signalling, and why it can't give you priority inheritance."
