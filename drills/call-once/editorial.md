Each check has a job:

- The **first**, without the lock, makes the common case cheap. On x86-64 an acquire load is a plain `mov`.
- The **second**, under the lock, stops threads that passed the first check together from running `f` again.

The first load must be `acquire`, and the store must be `release`. A thread that takes the fast path never touches the mutex, so this pair is the only thing that makes the initialised data visible to it. Double-checked locking with a plain `bool` or pointer is a famous broken pattern for that reason. The second load can be `relaxed`, because the mutex already orders it after the store.

Setting the flag after `f` returns also handles exceptions: if `f` throws, the flag stays false and `lock_guard` unlocks.

In real code, use a function-local `static`, which C++11 and later initialise exactly once, or `std::call_once`.

**Say it aloud:** "The release store publishes the initialised object, and the acquire load on the fast path is its partner."
