There are two locks with two jobs. `update_mutex_` puts updates in single file, so that each starts from the result of the one before. `pointer_mutex_` guards only the pointer, so readers never wait for the callback.

With only the pointer lock, two updates could copy the same version, and the second to publish would wipe out the first.

Destroying a large old version can take a while, so the solution swaps the pointer under the lock and lets the old one go **after** unlocking.

How this compares with RCU in the Linux kernel:

- The idea is the same: readers see one complete, unchanging version, and writers publish a new one with a single pointer store.
- Here a reader pays for a lock and two atomic updates of the reference count. In kernel RCU, entering a read section costs almost nothing. The writer pays instead, by waiting until every reader that might hold the old version has finished.

C++20 also has `std::atomic<std::shared_ptr<T>>`, which can replace `pointer_mutex_`. In libstdc++ it uses a tiny spinlock inside, so it isn't lock-free.

**Say it aloud:** "Readers get an immutable snapshot. Writers copy, modify and swap the pointer, and the old version goes when its last reader does."
