## Approach

**Task.** The promise holds the result, any exception, and the `waiter`: the coroutine to carry on with at the end. Awaiting a task stores the waiter and starts the task. `final_suspend` hands control back to the waiter, and `await_resume` moves the result out or rethrows.

**Loop.** One priority queue holds everything that's waiting, ordered by time and then by a counter. A spawned task is an entry that's due now. `run` takes the first entry, sets the clock and resumes it.

**Roots.** A spawned task has no waiter to receive an exception or free its frame. A small wrapper coroutine does both: it owns the task, records what it throws, and frees itself at the end. The loop lists these wrappers, so its destructor can destroy any that remain. Destroying a wrapper destroys the task in its frame, which destroys the task inside that, and so on inwards.

## Symmetric transfer

The simple way to start a task is to call `resume()` in `await_suspend`, and to call `waiter.resume()` at the end. Each is an ordinary nested call. If the task finishes at once, the waiter resumes **inside** it, starts the next task inside that, and the stack grows with every turn of the loop until the program crashes.

Returning a handle from `await_suspend` is different. The compiler leaves the current coroutine and jumps to the next one, in a **tail call**, so nothing is left on the stack. GCC only promises that in optimised builds, which is why the test runs in one.

## Complexity

O(log n) for each sleep or spawn, with n entries waiting. Starting and finishing a task is O(1), with one allocation for its frame.

## Follow-up questions

- **How would you wait for two tasks at once?** Start both, with a shared counter as the waiter. Whoever brings it to 0 resumes the parent.
- **How would you add a real socket?** `await_suspend` registers the descriptor with epoll and stores the handle. When the queue has nothing due, `run` calls `epoll_wait` with a timeout until the next timer.
- **How would you cancel a task that's asleep?** Its handle is in the queue, so destroying the frame alone would leave a dangling entry. Remove the entry when the awaiter is destroyed, or resume the task with an error so that it can clean up.
- **What changes with several threads?** The queue needs a lock, and a coroutine must not be resumed by another thread before it has finished pausing. It counts as paused as soon as `await_suspend` begins, so that function can't touch its own members after publishing the handle.
