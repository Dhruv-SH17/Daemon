Save the mask, set a mask with one bit, and put the old one back. If the constructor throws, the destructor doesn't run, so a failed pin changes nothing.

Affinity belongs to a **thread**, although the parameter is called `pid`. Passing 0 means the calling thread. Passing `getpid()` means the main thread, whichever thread makes the call.

When `sched_setaffinity` returns, the thread is already running on the new CPU.

**Say it aloud:** "Pinning stops this thread from moving. It doesn't stop other threads from using its core, so in production I'd isolate the core as well."
