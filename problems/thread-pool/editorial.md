## Approach

There are three separate problems.

**1. Getting the result back.** `std::packaged_task<R()>` wraps a callable and a promise. Calling it stores the return value, or the exception, in the shared state that the future reads. That covers `void`, references and exceptions, and an exception never escapes into the worker loop.

**2. Storing different types in one queue.** Each task has its own type, and may be move-only. `std::function` requires a copyable callable, so it can't hold a `packaged_task`. The usual workaround is a `shared_ptr<packaged_task>` captured by a copyable lambda. Here we write the type erasure directly: a base class with a virtual `run()`, and a derived template that holds the `packaged_task`.

**3. The queue and shutdown.** This is a blocking queue. Workers wait until there's a task or the pool is stopping. They leave only when the pool is stopping **and** the queue is empty, which is what drains it.

## Details that matter

- **Run the task without the lock.** Otherwise only one task runs at a time, and a task that calls `submit` deadlocks.
- **Check the flag and push under one lock.** If `submit` released the lock in between, the last worker could exit in the gap. The task would then never run, and its future would never become ready.
- **Set the flag under the lock.** Otherwise a worker can test its predicate, miss the change, and go to sleep just after the notification.
- **`notify_all` at shutdown.** Every worker has to wake up and leave.
- **`std::call_once` in `shutdown`.** A thread can only be joined once. `call_once` lets one caller do the work, and makes the others wait until it has finished.
- **A constructor that throws.** If starting the third thread fails, the destructor won't run, and destroying a joinable `std::thread` calls `std::terminate`. So stop and join the threads that did start, then rethrow.

## Complexity

`submit` is O(1): two or three allocations, a short critical section and a notification. Each task also costs a lock to take it from the queue, so tasks should be much longer than a microsecond or so, or be batched.

## Follow-up questions

- **How does this differ from `std::async`?** `std::async` may start a new thread for each call. Its future also blocks in its destructor until the task finishes, so ignoring the result makes the call synchronous. Futures from a `packaged_task` don't do that.
- **Why can waiting on a future inside a task deadlock?** If every worker waits for a task that's still in the queue, nobody is left to run it. Avoid such waits, or let a waiting worker run other tasks.
- **How would you reduce contention on the queue?** Give each worker its own queue, and let idle workers steal from the others. Steal from the opposite end to the one the owner uses.
- **How would you support arguments, as in `submit(f, args...)`?** Capture them in a lambda with `std::apply`, or with an init-capture pack in C++20. Copy or move them in, and use `std::ref` when the caller wants a reference. Letting callers pass a lambda is simpler.
- **What if shutdown should discard queued tasks?** Swap the queue out under the lock and destroy it. Each abandoned future then reports `std::future_error` with `broken_promise`, instead of hanging.
- **Would you use it on the hot path?** No. Allocation, a mutex and a possible wakeup all cause jitter. There, use pinned threads that poll preallocated queues.
