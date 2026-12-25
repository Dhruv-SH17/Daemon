A handle is a pointer to a paused function, so the scheduler is a queue of pointers. Take the front one, resume it, then ask `done()`: destroy it, or put it at the back.

Two details cause most bugs:

- **Pop before you resume.** The job may call `spawn`, which changes the queue.
- **Someone must own unfinished jobs.** They're in the queue, so the scheduler's destructor destroys them. `std::coroutine_handle` never frees anything by itself.

A switch here is a couple of function calls: nanoseconds, against a microsecond or more for a thread switch through the kernel. The price is that jobs must give up their turn. One that loops for 5 ms holds up all the others.

**Say it aloud:** "It's cooperative: no locks between jobs, but one slow job delays everyone."
